# MadBit32

Firmware para o **M5Stack Cardputer V1**, com um buddy de estética DEV/Rock. O projeto reúne expressões e reações, ferramentas de áudio, informações de clima, produtividade e alguns recursos de conectividade.

## Hardware e plataforma

- Placa: M5Stack Cardputer V1, com ESP32-S3 e 8 MB de flash.
- Tela: 240 × 135 pixels.
- Framework: Arduino, gerenciado pelo PlatformIO.
- Microfone e alto-falante integrados; USB CDC disponível para monitor serial durante a execução do firmware.

O alvo de compilação está configurado em `platformio.ini` como `m5stack-cardputer`.

## Funcionalidades

### Buddy e painel

- Rostos verdes em estilo de contorno; as expressões irônicas originais são o padrão.
- Reações a carinho, interação, bateria, horário, clima, conectividade, agenda, ruído e aplicativos.
- Controles de rotinas em **Menu > Configurações > Rotinas** para ativar/desativar reações a ruído, avisos de clima e Agenda, saudações por horário, alertas de conexão, comportamento ocioso do Buddy e avisos de bateria. As preferências ficam salvas no dispositivo.
- Frases DEV/Rock e sons curtos de notificação. A captura do microfone é suspensa enquanto o som é reproduzido.
- Cor do Buddy configurável no menu.
- Em **Menu > Configurações > Sistema**, teste os estilos **Contorno** e **Preenchido**. O modo preenchido usa a cor escolhida para o corpo e mantém contornos e detalhes em preto; contorno é o padrão.
- Carrossel horizontal com cinco telas, nesta ordem: Buddy, previsão do tempo, eventos de hoje, Spotify e tarefas. As telas de tarefas, eventos e Spotify não aparecem mais no menu.
- Previsão do tempo em tela própria: condições atuais em destaque e máximas/mínimas para cinco dias. O Buddy não aparece nessa tela.
- Aplicativo **Calendário** entre os primeiros itens do menu, com navegação por mês, dia e semana; os dias com eventos recebem um marcador e `ENTER` abre os eventos da data selecionada.

### Áudio e produtividade

- Monitor de ruído pelo microfone integrado, com classificação de silêncio e barulho e reações locais. Não grava áudio.
- A classificação usa histerese: considera silêncio até 1/4 do nível RMS de referência e entra em barulho a partir de 2/4; duas leituras consecutivas confirmam a mudança.
- Afinador cromático monofônico. Ao usá-lo, o monitor de ruído pausa para liberar o microfone.
- Pomodoro Brutal com ciclos de foco de 25 minutos e pausa de 5 minutos.
- Oráculo do Rock, lista de tarefas com até 20 itens e rolagem, eventos de hoje e QR code do repositório GitHub.
- Tela Spotify no carrossel com faixa atual, artista, capa e controles pela Web API. Requer Spotify Premium e um dispositivo ativo no Spotify Connect para controlar a reprodução.
- Na tela inicial, artista e faixa alternam com frases musicais e eventos da Agenda; a música aparece com maior frequência e tem prioridade sobre o texto dos eventos. Cada nova faixa em reprodução provoca uma reação musical do Buddy.
- Tela de status com diagnóstico do dispositivo e versão do firmware, nível e XP, métricas por ação e conquistas. O XP pode vir de carinho, ciclos Pomodoro concluídos, tarefas concluídas, notas acertadas no afinador e faixas Spotify novas em reprodução, com recompensa musical de 2 XP e intervalo de dez minutos.
- XP, nível, contagens por ação e conquistas são gravados no cartão microSD em `/MadBit32/buddy_stats.json`; a NVS interna continua como cópia de compatibilidade. Insira um cartão microSD para manter o progresso quando a memória interna for apagada.
- Diagnóstico de rede e relógio sincronizado por NTP quando há Wi-Fi.

### Clima

O clima usa os serviços gratuitos da [Open-Meteo](https://open-meteo.com/), sem chave de API. Configure a cidade em **Menu > Configurações > Aplicativos > Clima**; o padrão é São Paulo, SP. Ative ou desative as consultas automáticas e os avisos em **Configurações > Rotinas > Avisos de clima**. A tela de previsão ainda pode ser aberta manualmente quando a rotina está desligada. Com a rotina ativa e Wi-Fi conectado, o firmware busca as condições atuais e a previsão diária de cinco dias, atualizando os dados a cada 15 minutos. A tela principal também mostra a temperatura e o ícone do clima.

### Wi-Fi e preferências do dispositivo

Em **Menu > Configurações > Rede**, busque as redes próximas, escolha uma e digite a senha. O firmware guarda até cinco perfis nas preferências locais do ESP32 (NVS); ao iniciar, tenta as redes salvas na ordem exibida até encontrar uma disponível e volta a tentar periodicamente se perder a conexão. Uma rede adicionada ou conectada manualmente passa para o início da lista. Em **Redes salvas**, `ENTER` conecta e `R` remove um perfil. Se os cinco espaços estiverem ocupados, remova um perfil antes de salvar outra rede. As credenciais antigas de uma única rede são migradas para a lista na primeira inicialização desta versão. A senha aparece na tela enquanto é digitada. Em **Menu > Configurações > Sistema**, ajuste o brilho da tela. O LED RGB fica apagado fora do afinador e indica a afinação com brilho máximo; enquanto o afinador estiver aberto, o backlight também sobe ao máximo e volta ao valor configurado ao sair. No Cardputer v1.1, a placa pode não alimentar corretamente o LED RGB quando o backlight está abaixo de 100%. O Buddy pode usar nove cores: verde, ciano, amarelo, branco, azul, roxo, rosa, laranja e vermelho.

### Google Agenda

A integração consulta os eventos de todas as agendas próprias ou inscritas na conta Google que autorizou o Apps Script, incluindo agendas compartilhadas, por meio de um Web App. O Cardputer não recebe a senha da conta Google. Uma agenda compartilhada precisa estar adicionada à conta usada pelo script. Configure o serviço assim:

1. Crie um projeto em [script.google.com](https://script.google.com/) e copie `google_calendar/Code.gs` para o editor. A versão atual mantém a consulta diária v3 para os avisos e inclui os modos v4 de resumo mensal e eventos por data usados pelo aplicativo Calendário.
2. Em **Project Settings > Script properties**, crie `CALENDAR_DEVICE_KEY` com uma chave longa e aleatória. Guarde-a como segredo.
3. Execute `authorizeCalendar` e conceda a permissão de leitura das agendas. A função retorna quantas agendas a conta pode acessar.
4. Em **Deploy > New deployment > Web app**, escolha **Execute as me** e **Who has access: Anyone**. Implante e copie a URL terminada em `/exec`.
5. Copie `include/GoogleCalendarCredentials.example.h` para `include/GoogleCalendarCredentials.h`. Preencha `GOOGLE_CALENDAR_ENDPOINT` com a URL `/exec` e `GOOGLE_CALENDAR_KEY` com a mesma chave definida no passo 2.
6. Atualize a implantação do Web App. No Cardputer, use **Menu > Configurações > Rotinas > Avisos da Agenda** para ativar ou desativar sincronização e avisos de eventos. O intervalo de consulta, entre 1 e 60 minutos, continua em **Configurações > Aplicativos > Google Agenda**. Os eventos de hoje aparecem no carrossel lateral enquanto a rotina está ativa. O aplicativo Calendário faz consultas sob demanda enquanto está aberto, mesmo que a rotina esteja desativada: busca o resumo ao abrir ou mudar de mês e os detalhes ao abrir um dia. Os três modos usam as mesmas agendas e ordenam os eventos por horário. Esses dados não substituem a lista diária usada pelos avisos.

`GoogleCalendarCredentials.h` é um arquivo local ignorado pelo Git e é compilado junto com o firmware. Sem ele, o restante do firmware pode funcionar, mas a agenda não terá credenciais. **Não publique esse arquivo nem um binário compilado com sua chave pessoal:** os valores incluídos em um firmware podem ser extraídos dele. A chave protege o endpoint; trate-a como senha e regenere-a se for exposta. A integração não depende de cartão SD.

## Controles

| Controle | Ação |
| --- | --- |
| `ENTER` | Abrir menu ou confirmar a opção selecionada |
| Setas `↑` / `↓` ou `;` / `.` | Navegar em menus e listas |
| Setas `←` / `→` ou `,` / `/` | Percorrer o carrossel Buddy → clima → eventos → Spotify → tarefas; a navegação dá a volta |
| `;` / `.` nas telas de tarefas e eventos | Navegar pela lista |
| `FN` + `←` / `→` no Calendário | Mudar de mês |
| `←` / `→` no Calendário | Mudar o dia selecionado |
| `↑` / `↓` no mês do Calendário | Mover a seleção uma semana |
| `ENTER` no Calendário | Abrir os eventos do dia; em detalhes, voltar ao mês |
| `;` / `.` nos eventos do Calendário | Rolar a lista de eventos |
| `R` no Calendário | Atualizar o mês ou o dia exibido |
| `A` / `R` na tela de tarefas | Adicionar / remover tarefa; limite de 20 itens |
| `R` na tela de eventos | Atualizar os eventos |
| `ENTER` na tela Spotify | Play / pause |
| `;` / `.` na tela Spotify | Faixa anterior / próxima |
| `R` na tela Spotify | Atualizar a faixa atual |
| `ESC` ou tecla `` ` `` | Voltar |
| `S` ou `TAB` | Abrir o status |
| Botão lateral G0 | Fazer carinho; pressão longa ou toque duplo intensifica a reação |
| `R I F F` na tela do Buddy | Atalho para uma reação musical |

As teclas de pontuação indicadas correspondem às teclas que exibem as setas na camada Fn do teclado do Cardputer.

## Compilar e gravar

Instale o VS Code com a extensão PlatformIO ou a CLI do PlatformIO. Na raiz do repositório:

```bash
pio run -e esp32s3
pio run -e esp32s3 --target upload
pio device monitor -b 115200
```

O perfil usa o modo de hardware USB Serial/JTAG (`ARDUINO_USB_MODE=1`) e mantém o USB CDC ativo desde a inicialização (`ARDUINO_USB_CDC_ON_BOOT=1`); os logs de depuração do firmware estão desativados. O upload usa os resets `usb-reset` e `watchdog-reset` para entrar e sair do bootloader sem pressionar G0. A primeira gravação com este modo pode exigir entrada manual no modo de download para substituir o firmware anterior; depois, os uploads reiniciam o ESP32-S3 automaticamente antes e depois da gravação. O firmware não alterna para armazenamento em massa USB nem reinicia ao sair de uma tela de armazenamento. A compilação pode ser feita sem `GoogleCalendarCredentials.h`; nesse caso, a integração com a agenda fica sem configuração. Para instruções específicas de hardware e áudio, veja os comentários em `src/main.cpp`, `include/PdmMicCapture.h` e `include/personality/ArpeggioPlayer.h`.

## Estrutura do projeto

```text
google_calendar/   Web App do Google Apps Script
include/           Configurações, tela, teclado, microfone, áudio e rotinas
include/apps/      Aplicativos nativos, incluindo afinador, tarefas e QR code
include/personality/ Rostos, frases, progresso, bateria e sons do Buddy
include/routines/  Rotina de ruído e classificação do microfone
scripts/           Integração da versão VERSION ao build do PlatformIO
src/main.cpp       Inicialização, navegação e integração das telas
test_host/         Testes de lógica que podem rodar no computador
assets/            Imagens de referência das expressões
```

## Versões, changelog e Releases

O arquivo `VERSION` é a versão SemVer vigente. **Cada PR destinado à `main` deve avançar a versão e acrescentar uma seção correspondente em `CHANGELOG.md`**; o check “Versão e changelog / validar” confere os dois requisitos.

- Correção ou documentação: incremento `patch` (por exemplo, `0.1.0` → `0.1.1`).
- Funcionalidade compatível: incremento `minor` (por exemplo, `0.1.0` → `0.2.0`).
- Mudança incompatível: incremento `major` (antes de `1.0.0`, mudanças incompatíveis permanecem na série `0.x`).

Quando a mudança de `VERSION` chega à `main`, o GitHub Actions cria a tag `vX.Y.Z` e uma GitHub Release com notas geradas a partir dos PRs. Esta etapa publica a versão e suas notas; **não anexa um binário do firmware**. Para impedir merges sem a validação, configure as regras da branch `main` para exigir o check “Versão e changelog / validar”.

A versão `0.1.0` foi a primeira Release gerenciada, com a tela de previsão do tempo. A versão `0.2.0` adicionou o carrossel de tarefas e eventos de hoje; a `0.3.0` trouxe o aplicativo Calendário; a `0.4.0`, o gerenciamento de várias redes Wi-Fi; a `0.5.0`, os controles centralizados de rotinas; a `0.5.1` e `0.5.2`, melhorias no afinador e na aparência do Buddy; a `0.6.0`, eventos de agendas compartilhadas; e a `0.7.0`, a serial USB durante o uso normal. A versão `0.7.1` adicionou um controlador determinístico de humor para selecionar as reações do Buddy a foco, ruído, conectividade, clima, Agenda e afinação; `0.8.0` adicionou a tela Spotify ao carrossel; `1.0.0` adiciona QR code do repositório, persistência de progresso no microSD e otimizações de tamanho, além de remover as funções BLE não utilizadas. As PRs anteriores à `0.1.0` estão registradas no changelog como histórico sem tags ou Releases.

## Segurança de credenciais

- Não inclua tokens, senhas ou chaves reais em commits, issues, logs ou exemplos.
- O arquivo local `include/GoogleCalendarCredentials.h` está no `.gitignore`; use o arquivo de exemplo como modelo.
- Credenciais compiladas no firmware fazem parte do binário e não são adequadas para um firmware público. Gere um binário sem credenciais pessoais antes de distribuir o projeto.

## Spotify

1. Crie um aplicativo no Spotify Developer Dashboard e adicione `http://127.0.0.1:8888/callback` como Redirect URI.
2. Execute `python3 scripts/spotify_auth.py` e informe o Client ID. O navegador abrirá o consentimento Spotify; o script usa OAuth PKCE e grava o refresh token em `include/SpotifyCredentials.h`, que é ignorado pelo Git.
3. Compile e grave o firmware. Conecte o Cardputer ao Wi-Fi, inicie uma reprodução no Spotify em um dispositivo ativo e abra a tela Spotify pelo carrossel.

O escopo solicitado limita-se a ler o estado atual e controlar a reprodução. O token de atualização dá acesso à conta autorizada: não o compartilhe nem publique o binário compilado com ele. Se não houver credenciais, a tela continua disponível e informa como configurar.
