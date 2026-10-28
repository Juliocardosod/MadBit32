# MadBit32 — Buddy motoqueiro, roqueiro e fã de anime para M5Cardputer

**MadBit32** é um firmware para o **M5Cardputer v1.0** (baseado na placa **Stamp-S3A / ESP32-S3**), projetado para transformar o dispositivo em um buddy autônomo, irônico e interativo, com estética de moto, rock e anime.

---

## 📸 1. Layout Visual & UI/UX

A interface foi projetada para otimizar o display IPS ST7789 de **240x135 pixels**:

*   **Tela principal:** sem menus ou atalhos visíveis; o buddy ocupa uma área ampliada (`144x96`), as frases aparecem centralizadas abaixo e os cantos superiores mostram temperatura com ícone de condição climática e o Wi-Fi quando conectado.
*   **Expressões:** 16 sprites pixel-art, em quatro grupos com quatro variações: ironia, música, barulho e curiosidade. O carinho usa a expressão musical com olhos de coração; manter o botão G0 pressionado muda a expressão e acrescenta brilhos.
*   **Comportamento:** ruído, silêncio, clima, Wi-Fi, hora local, agenda, bateria, apps, teclado e botão G0 selecionam reações e grupos de frases próprios. A curiosidade por inatividade só aparece depois de 45 segundos sem interação.
*   **Idade do Buddy:** permanece jovem acima de 50% de bateria, começa a envelhecer entre 21–50%, fica mais velho entre 11–20% e vira esqueletinho até 10%.

---

## ⌨️ 2. Mapeamento de Teclas & Apps

O controle de navegação e disparo de aplicativos é feito exclusivamente via teclado do Cardputer:

| Tecla / Atalho | Módulo / Ação | Descrição |
| :--- | :--- | :--- |
| **Setas `↑` / `↓`** | Navegação | Move a seleção no menu. |
| **`ENTER`** | Abrir | Entra no menu ou abre a opção selecionada. |
| **Tecla `` ` ``** | Voltar | Usa a tecla que tem ESC na camada Fn, sem pressionar Fn. |
| **`;` / `,` / `.` / `/`** | Navegar | Usam as teclas que têm ↑ / ← / ↓ / → na camada Fn, sem pressionar Fn. |
| **`S`** / **`TAB`** | Status | Abre o painel de métricas do sistema. |
| **Setas `←` / `→`** | Configurações | Ajusta o brilho da tela. |
| **Botão G0 lateral** | Carinho | Toque mostra olhos de coração; segurar ou dar dois toques mostra a expressão com brilhos. |
| **`R I F F` na tela inicial** | Segredo | Sequência digitada em até 1,8 segundo ativa uma reação musical. |

---

## 🛠️ 3. Arquitetura do Sistema & Dependências

*   **Framework:** Arduino / PlatformIO
*   **Placa Target:** `m5stack-stamps3` (ESP32-S3)
*   **Ecossistema Core:** `M5Cardputer` (com gerenciamento nativo de energia e periféricos).

### Apps nativos

Pomodoro Brutal, Oráculo do Rock e Afinador cromático são telas nativas do firmware Arduino e estão disponíveis no menu do Cardputer. O Pomodoro oferece ciclos de foco de 25 minutos e pausa de 5 minutos; o Oráculo sorteia respostas sem repetição imediata; o Afinador mostra nota, oitava, frequência e desvio em cents pelo microfone integrado. Mantém a última leitura com o aviso “Sem sinal” e procura frequências de aproximadamente 30 a 1000 Hz. A leitura é monofônica; acordes simultâneos podem confundir o detector. Ao abrir o Afinador, a rotina de detecção de barulho pausa para liberar o microfone.

O menu oferece configuração de **Wi-Fi e rede**. A tela Wi-Fi busca redes próximas; ao selecionar uma rede protegida, o Buddy pede a senha, mostra os caracteres durante a digitação e aguarda a conexão por até 20 segundos. Após conectar, SSID e senha são salvos na memória NVS para reconexão depois de reiniciar ou perder o sinal. A senha não fica disponível como campo de configuração. Essa tela também configura a cidade, que por padrão é São Paulo, SP. A temperatura vem da Open-Meteo quando há Wi-Fi e atualiza a cada 15 minutos.

### Google Agenda

O Cardputer não recebe a senha Google. Um Web App protegido por chave, hospedado no Google Apps Script, lê os eventos do dia da agenda padrão. URL e chave ficam em `include/CalendarConfig.h`; ativação e intervalo podem ser alterados no menu **Google Agenda**. A tela **Eventos de hoje** lista os compromissos. Na tela principal, um sino aparece abaixo do Wi-Fi enquanto houver evento ativo ou futuro hoje. Durante um evento com horário marcado, a barra alterna o horário de início-fim e título com as frases de comportamento do Buddy.

1. Crie um projeto em [script.google.com](https://script.google.com/) e cole `google_calendar/Code.gs` no editor.
2. Em **Project Settings > Script properties**, adicione `CALENDAR_DEVICE_KEY` com uma chave aleatória longa, somente letras e números. Guarde-a.
3. Execute `authorizeCalendar` no editor e aceite a permissão de leitura do Google Agenda.
4. Em **Deploy > New deployment > Web app**, selecione **Execute as me** e **Who has access: Anyone**. Implante e copie a URL terminada em `/exec`.
5. No arquivo `include/CalendarConfig.h`, cole a URL `/exec` em `GOOGLE_CALENDAR_ENDPOINT` e a chave em `GOOGLE_CALENDAR_KEY`. Atualize a implantação do Web App para publicar o novo código. No Cardputer, use **Menu > Google Agenda** para ativar ou desativar os avisos e escolher o intervalo de 1 a 60 minutos. Por padrão, a integração começa ativada.

A URL é pública, mas o endpoint só retorna eventos quando a chave confere. Trate essa chave como senha e regenere-a na propriedade do script se ela for exposta. O aviso cobre eventos com horário definido; eventos de dia inteiro não geram alerta.

### GitHub / projetos

O monitor consulta periodicamente a atividade da conta `Juliocardosod`, incluindo eventos privados, pedidos de revisão em PRs abertos e execuções recentes do GitHub Actions em todos os repositórios autorizados. Ele avisa sobre tarefas atribuídas, pedidos de revisão, revisões recebidas, PRs integrados, issues concluídas, versões publicadas e builds com falha. Cada marco pessoal de PR integrado, issue concluída ou release publicada concede 20 XP; uma sincronização pode conceder no máximo três recompensas. A primeira consulta cria uma linha de base e não recompensa atividade antiga.

1. Em [GitHub Fine-grained personal access tokens](https://github.com/settings/personal-access-tokens/new), crie um token com **Repository access: All repositories** e validade definida. Selecione somente permissões de leitura: **Account permissions > Events: Read-only**, **Repository permissions > Actions: Read-only** e **Pull requests: Read-only**. **Metadata: Read-only** também é necessária para listar os repositórios e costuma vir pré-selecionada. Repositórios de organizações podem exigir aprovação do administrador. O GitHub mostra o token apenas na criação; guarde-o para digitá-lo no Cardputer.
2. No Cardputer, abra **Menu > Configurações > Aplicativos > GitHub projetos**, escolha **Token: definir** e digite o token. A entrada fica oculta. O token é guardado em Preferences/NVS e não é gravado no código-fonte.
3. Ative **Monitor**, ajuste o intervalo de 5 a 60 minutos (10 minutos por padrão) e escolha se deseja os avisos e o XP de projeto.

O monitor consulta enquanto o Buddy está na tela principal. A primeira sincronização não gera avisos antigos. A API de atividade do GitHub pode atrasar eventos em até 6 horas; os checks de revisões pendentes e GitHub Actions são consultados diretamente.

O token é somente de leitura, mas a memória flash do firmware não está configurada com criptografia. Alguém com acesso físico ao aparelho pode recuperá-lo; limite-o a essas permissões e revogue-o nas configurações do GitHub se perder o Cardputer.

### Diretorio do Projeto (`src/`)

```
src/
└── main.cpp                         # Loop, telas e leitura do teclado
include/
├── StateMachine.h                   # Estados e navegação da interface
├── KeyboardControls.h               # Compatibilidade entre mapas de teclas M5
├── GitHubSettings.h                 # Token, intervalo e filtros do monitor GitHub
├── GitHubActivity.h                 # Polling de eventos, PRs e GitHub Actions
├── routines/
│   ├── Routine.h                    # Contrato e eventos das rotinas
│   ├── RoutineManager.h             # Registro e atualização sem alocação dinâmica
│   ├── SoundLevelClassifier.h       # Limiares, histerese e debounce do som
│   └── AmbientNoiseRoutine.h        # Leitura local do microfone
└── personality/
    ├── Bitmaps.h                    # Sprites XBitmap do buddy
    ├── ArpeggioPlayer.h             # Arpejos RTTTL pelo I2S do NS4168
    ├── FaceSelector.h               # Sorteio de variações por reação
    ├── PhraseSelector.h              # Falas irônicas por reação, sem repetir em sequência
    └── BatteryAge.h                 # Estágios de idade ligados à bateria
```

As frases ficam visíveis por 5 segundos; as falas espontâneas voltam após um intervalo aleatório de 45 segundos a 2 minutos. Existem 22 grupos com 16 frases cada, sem repetição imediata dentro do grupo: ironia, música, barulho, silêncio, curiosidade, esqueleto, dev, clima, bateria, carinho, hora do dia, agenda, Pomodoro, interação, seis condições climáticas e estados da internet. Sol, nuvens, chuva, tempestade, calor e frio usam grupos distintos. Mudanças de ruído e silêncio respeitam um intervalo mínimo de 30 segundos entre falas.

A rotina de som usa o microfone integrado, sem rede e sem salvar gravações. Ela compara o nível RMS de blocos curtos com limiares de silêncio e barulho; duas leituras consecutivas confirmam uma mudança para evitar oscilações. Os limiares iniciais são referências e podem precisar de ajuste conforme o ambiente e a unidade.

O clima gera uma reação quando a condição muda ou a temperatura varia pelo menos 5 °C; consulta novamente a cada 15 minutos depois de obter uma temperatura válida. A disponibilidade da internet é inferida pelas respostas HTTP do clima e da agenda, sem confundir perda de Wi-Fi com perda de internet: duas falhas de transporte seguidas geram uma reação, e a recuperação gera outra. A agenda avisa uma vez quando o próximo evento entra na janela de 30 minutos e outra vez ao entrar na janela de 10 minutos; se o evento já estiver a menos de 10 minutos quando for detectado, recebe apenas o aviso mais próximo.

O áudio usa `ESP8266Audio` (`AudioGeneratorRTTTL` + `AudioOutputI2S`) como no caminho RTTTL do Bruce, direcionado ao amplificador NS4168 do Cardputer V1: BCLK G41, LRCLK G43 e DOUT G42. Antes de iniciar o I2S, a captura do microfone é encerrada; ela é retomada após liberar a saída. Cada arpejo tem três notas: riff Em no boot e ao digitar `R I F F`, A maior ao começar a carregar, D maior ao completar a carga, B diminuto para ruído (intervalo mínimo de 90 segundos) e o trítone B–F–B quando a bateria chega a 15% ou menos. O alerta de bateria toca uma vez por descarga e só rearma quando a carga passa de 17%. A proteção contra reset durante a reprodução fica em RTC RAM e só omite o riff no boot imediatamente seguinte; não deixa o áudio bloqueado nem grava a flash a cada aviso.

O envelhecimento usa o percentual de bateria e consulta a leitura a cada 15 segundos. Os limites ficam centralizados em `include/personality/BatteryAge.h` para ajuste posterior.

Quando o Wi-Fi está disponível, o relógio sincroniza via NTP no fuso de São Paulo. O Buddy cumprimenta uma vez em cada período do dia e guarda os períodos já anunciados. A agenda gera um lembrete até 10 minutos antes do próximo evento com horário. O total de ciclos Pomodoro concluídos e dias com compromissos é salvo na memória local e aparece em **Status e diagnóstico**. O botão G0 lateral aceita toque, pressão longa e toque duplo como carinho, sem usar GPIO diretamente.

---

## ⚠️ 4. Regras Críticas de Hardware (Para Devs e IAs)

Para evitar os conhecidos problemas de **bootloop**, **ecrã piscando** ou **deadlock de barramento SPI/I2S**, siga rigorosamente os princípios abaixo:

1.  **Inicialização de Energia:**
    *   Sempre utilize `M5Cardputer.begin(cfg, true);` no `setup()` e defina `cfg.fallback_board = m5::board_t::board_M5Cardputer`. O alvo e o fallback devem corresponder ao Cardputer V1.
2.  **Uso do Buzzer / Áudio:**
    *   Use I2S para o amplificador NS4168; não configure `BUZZER_PIN` ou `pinMode()` diretamente em pinos compartilhados. O Cardputer V1 usa BCLK G41, DOUT G42 e LRCLK G43; suspenda a captura do microfone enquanto o áudio toca e libere o I2S antes de retomar a captura.
3.  **Biblioteca de Vídeo:**
    *   Use **apenas** `M5Cardputer.Display` (Driver nativo `M5GFX`). Mantenha a biblioteca `TFT_eSPI` fora do projeto para evitar conflitos de inicialização do ST7789.
4.  **Tratamento de Teclado:**
    *   Sempre filtre a leitura do teclado com `M5Cardputer.Keyboard.isChange() && M5Cardputer.Keyboard.isPressed()`. Ler `isPressed()` de forma contínua sem verificar `isChange()` causará reincidências contínuas e execução infinita de comandos.

---

## 🚀 5. Compilação e Flash

1. Abra o projeto no **VS Code** com a extensão **PlatformIO**.
2. Conecte o M5Cardputer via cabo USB-C.
3. Execute o upload:
   ```bash
   pio run --target upload
   ```
4. Abra o monitor serial (115200 baud) para depuração:
   ```bash
   pio device monitor
   ```

---

## 🔮 6. Roadmap / Próximos Passos

- [ ] Adicionar busca de redes Wi-Fi e Scanner BLE.
- [x] Detectar silêncio/barulho pelo microfone e acionar reações locais.
- [ ] Implementar os dois modos de operação do buddy.
- [x] Implementar Pomodoro Brutal, Oráculo do Rock e Afinador FFT como apps nativos do firmware Cardputer.
