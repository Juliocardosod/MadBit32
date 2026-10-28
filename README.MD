# MadBit32

Firmware para o M5Stack Cardputer que transforma o aparelho em um buddy de mesa com personalidade de moto, rock e anime. O Buddy reage ao ambiente, acompanha rotinas e projetos, oferece ferramentas rápidas e pode ser configurado pelo teclado integrado.

## Funcionalidades

### Buddy e expressões

- Faces irônicas originais como expressão padrão, com variações para reduzir repetições.
- Reações a ruído e silêncio, clima, internet, Wi-Fi, agenda, bateria, horário, interação, afinador e rotinas.
- Frases temáticas de DEV e Rock, com intervalo para evitar falas repetitivas.
- Carinho pelo botão G0: toque, pressão longa e toque duplo.
- Cor do Buddy configurável: verde, ciano, amarelo ou branco. Verde é o padrão.
- Nível, XP, métricas e conquistas em **Menu > Status e diagnóstico**.

### Microfone e áudio

- Monitor de ruído local pelo microfone integrado; o áudio não é gravado nem enviado à rede.
- Afinador cromático pelo microfone, com nota, oitava, frequência e desvio em cents.
- Afinador monofônico, aproximadamente de 30 a 1.000 Hz; acordes podem confundir a leitura.
- Pomodoro com ciclos de 25 minutos de foco e 5 minutos de pausa.
- Arpejos de notificação no alto-falante. A captura do microfone pausa enquanto o afinador ou a reprodução de áudio usa o I2S compartilhado.

### Aplicativos e ferramentas

- **Oráculo do Rock:** respostas aleatórias sem repetir a resposta imediatamente anterior.
- **Lista de tarefas:** tarefas locais no aparelho.
- **Diagnóstico de rede:** estado do Wi-Fi e da internet, endereço IP, gateway, clima e agenda.
- **Scanner BLE:** busca dispositivos próximos.
- **Teclado BLE:** usa o Cardputer como teclado Bluetooth para um host pareado.
- **Armazenamento USB:** apresenta o microSD ao computador como unidade removível.

### Rede e serviços

- Configuração de Wi-Fi pelo menu, com busca de redes e cadastro da senha pelo teclado. SSID e senha ficam em Preferences/NVS para reconexão.
- Clima da cidade escolhida, consultado na Open-Meteo. São Paulo, SP é a cidade inicial; a atualização ocorre a cada 15 minutos.
- Google Agenda: mostra eventos do dia, indica compromissos próximos e apresenta lembretes.
- GitHub: acompanha atividade da conta configurada, repositórios autorizados, PRs, revisões, issues, releases e builds recentes do Actions. O monitor permite filtrar avisos e XP.
- A primeira sincronização do GitHub estabelece uma linha de base e não recompensa eventos antigos. A API de eventos pode atrasar em até seis horas; alguns estados de PR e Actions são consultados diretamente.

Marcos pessoais de PR integrado, issue concluída ou release publicada concedem 20 XP, com limite de três recompensas por sincronização. Ações do afinador, Pomodoro, tarefas e carinho também contribuem para o progresso.

## Teclas e navegação

| Tecla ou atalho | Ação |
| --- | --- |
| `ENTER` na tela inicial | Abre o menu |
| Setas `↑` / `↓` | Navegam em listas e menus |
| `;` / `.` | Atalhos para cima / baixo |
| `,` / `/` | Atalhos para esquerda / direita e ajustes |
| Tecla `` ` `` | Voltar; é a tecla que tem ESC na camada Fn |
| `S` ou `TAB` | Abre Status e diagnóstico, quando disponível |
| Botão lateral G0 | Carinho; toque, pressão longa ou toque duplo |
| Sequência `R I F F` na tela inicial | Reação musical e arpejo |

Atalhos específicos aparecem no rodapé de cada aplicativo. No Pomodoro, `P` pausa/retoma e `R` reinicia. No afinador, a rotina de monitoramento de ruído pausa enquanto o app usa o microfone.

## Credenciais no microSD

Google Agenda e GitHub leem as credenciais de um arquivo local no cartão. Elas não são definidas no código-fonte nem embutidas no build.

### Criar o arquivo

1. Copie [`madbit-google-credentials.example.ini`](madbit-google-credentials.example.ini) para a raiz do microSD e renomeie para `madbit-google-credentials.ini`.
2. Copie [`madbit-github-credentials.example.ini`](madbit-github-credentials.example.ini) para a raiz do microSD e renomeie para `madbit-github-credentials.ini`.
3. Preencha os campos necessários, sem aspas e sem espaços antes ou depois do `=`:

```ini
GOOGLE_CALENDAR_ENDPOINT=https://script.google.com/macros/s/SEU_DEPLOYMENT_ID/exec
GOOGLE_CALENDAR_KEY=SUA_CHAVE_DO_APPS_SCRIPT
```

No arquivo `madbit-github-credentials.ini`, preencha:

```ini
GITHUB_TOKEN=SEU_FINE_GRAINED_TOKEN
```

Cada integração lê somente o seu próprio arquivo. Os dois arquivos são opcionais; deixe de copiar o exemplo da integração que não usa. O firmware ignora linhas iniciadas por `#` ou `;`. Não coloque comentários no fim de uma linha com credencial. Os arquivos são lidos durante a inicialização; reinicie o Cardputer depois de criá-los ou alterá-los.

Se você já usava `madbit-credentials.ini`, mova `GOOGLE_CALENDAR_ENDPOINT` e `GOOGLE_CALENDAR_KEY` para `madbit-google-credentials.ini`, e `GITHUB_TOKEN` para `madbit-github-credentials.ini`. O firmware novo não lê mais o arquivo combinado; apague-o do cartão depois da migração.

O cartão também pode ser acessado pelo próprio Cardputer: abra **Menu > Configurações > Armazenamento USB**, copie o arquivo enquanto a unidade estiver conectada ao computador, ejete-a com segurança e só então saia da tela USB pelo atalho `` ` ``. O Cardputer reinicia e carrega as credenciais.

### Google Agenda

1. Crie um projeto em [Google Apps Script](https://script.google.com/) e cole o código de [`google_calendar/Code.gs`](google_calendar/Code.gs).
2. Em **Project Settings > Script properties**, crie `CALENDAR_DEVICE_KEY` com uma chave aleatória longa. Use somente letras e números e não a reutilize em outro serviço.
3. Execute `authorizeCalendar` no editor e autorize a leitura do Google Agenda.
4. Em **Deploy > New deployment > Web app**, escolha **Execute as me** e **Who has access: Anyone**. Implante e copie a URL terminada em `/exec` para `GOOGLE_CALENDAR_ENDPOINT`.
5. Copie o mesmo valor de `CALENDAR_DEVICE_KEY` para `GOOGLE_CALENDAR_KEY` no arquivo `madbit-google-credentials.ini` do microSD. Atualize a implantação do Web App após alterações no script.
6. No Cardputer, abra **Menu > Eventos de hoje** ou **Menu > Configurações > Aplicativos > Google Agenda** para ativar os avisos e ajustar o intervalo de consulta entre 1 e 60 minutos.

A URL do Web App é pública; o script só deve retornar os eventos quando a chave informada confere. Eventos de dia inteiro aparecem na lista, mas não geram lembrete de horário.
O firmware valida o certificado HTTPS do Google Apps Script; a raiz pública de confiança fica no código e não é uma credencial de acesso.

### GitHub e repositórios privados

1. Crie um [fine-grained personal access token](https://github.com/settings/personal-access-tokens/new) com validade definida.
2. Escolha **All repositories** se quiser incluir todos os seus repositórios, inclusive privados. Selecione apenas permissões de leitura: **Account permissions > Events: Read-only** e **Repository permissions > Actions: Read-only** e **Pull requests: Read-only**. **Metadata: Read-only** também é necessária e normalmente já vem selecionada. Organizações podem exigir aprovação.
3. Copie o token para `GITHUB_TOKEN` no arquivo `madbit-github-credentials.ini` do microSD. O GitHub só mostra o valor completo ao criá-lo.
4. No Cardputer, abra **Menu > Configurações > Aplicativos > GitHub projetos**. Ative o monitor, ajuste o intervalo entre 5 e 60 minutos e escolha se quer avisos e XP.

O token do GitHub e a chave do Apps Script são carregados para a memória durante o uso e não são salvos em Preferences/NVS. O firmware também remove o token salvo por versões anteriores. Se um arquivo ou o cartão for perdido, revogue o token no GitHub e troque a chave do Apps Script.

**Os arquivos no microSD ficam em texto simples.** Qualquer pessoa com acesso ao cartão — inclusive pelo modo Armazenamento USB — pode copiar as credenciais. Use tokens individuais, somente de leitura e com prazo de validade; não compartilhe os arquivos nem os adicione ao Git. `.gitignore` exclui os nomes dos arquivos reais; os exemplos versionados contêm somente campos vazios.

> **Antes de tornar o repositório público:** uma versão anterior continha uma chave do Apps Script no código. A remoção do arquivo atual não apaga commits antigos. Revogue e substitua essa chave antes de publicar; depois, avalie a limpeza do histórico Git para não distribuir o valor antigo.

As credenciais de Wi-Fi são independentes desse arquivo e continuam armazenadas localmente em NVS. O firmware atual não configura criptografia de flash/NVS; acesso físico ao aparelho pode expor dados locais.

## Hardware e dependências

- M5Stack Cardputer V1/V1.1, com Stamp-S3/ESP32-S3, display ST7789 de 240 x 135, microfone, alto-falante, teclado e microSD.
- PlatformIO, framework Arduino e placa `m5stack-cardputer`.
- Bibliotecas: M5Cardputer, ArduinoJson, NimBLE-Arduino e ESP8266Audio.
- Cartão microSD formatado e funcional para usar Google Agenda ou GitHub.

O Cardputer compartilha recursos de áudio entre microfone e alto-falante. O firmware encerra a captura antes de usar o I2S para áudio e a retoma ao terminar. A sensibilidade do monitor de ruído pode variar conforme o ambiente e a unidade.

## Compilar e gravar

1. Abra o projeto no VS Code com a extensão PlatformIO.
2. Conecte o Cardputer por USB-C.
3. Compile com `pio run` ou grave com `pio run --target upload`.
4. Para depuração serial, use `pio device monitor` (115200 baud).

O workflow do GitHub Actions compila o firmware em pull requests para `main`. **Atualização OTA pelo próprio firmware ainda não está implementada.**

## Estrutura principal

```text
src/main.cpp                    Loop principal, telas e teclado
include/DeviceCredentials.h     Leitura das credenciais no microSD
include/CalendarConfig.h        Valores padrão de ativação e intervalo da agenda
include/GoogleCalendar.h        Integração com a agenda
include/CalendarSettings.h      Ativação e intervalo da agenda
include/GitHubActivity.h        Polling de eventos, PRs e Actions
include/GitHubSettings.h        Preferências do monitor GitHub
include/UsbMassStorage.h        Compartilhamento USB do microSD
include/WifiSettings.h          Configuração de Wi-Fi
include/WeatherSettings.h       Configuração da cidade do clima
include/SystemSettings.h        Brilho, volume e cor do Buddy
include/apps/NativeApps.h       Pomodoro, Oráculo, afinador, tarefas e BLE
include/routines/               Rotinas e classificação de ruído
include/personality/            Faces, falas, XP, conquistas e áudio
google_calendar/Code.gs         Web App do Google Apps Script
test_host/                      Testes host existentes
.github/workflows/              Compilação de PRs no GitHub Actions
```

## Limitações conhecidas

- O afinador é monofônico e pode errar com acordes ou ruído alto.
- Os níveis de silêncio e ruído podem precisar de calibração no ambiente.
- A sincronização do Google Agenda depende de Wi-Fi, internet, horário NTP e configuração válida no microSD.
- O scanner BLE só lista dispositivos próximos; ele não duplica notificações do celular.
- O microSD compartilhado por USB pode ser removido ou editado pelo computador. Sempre ejete com segurança.
- Não há atualização OTA no firmware atual.
