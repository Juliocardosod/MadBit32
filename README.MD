# MadBit32

Firmware para o **M5Stack Cardputer V1**, com um buddy de estética DEV/Rock. O projeto reúne expressões e reações, ferramentas de áudio, informações de clima, produtividade e alguns recursos de conectividade.

## Galeria

| Tela inicial | Previsão do tempo |
| --- | --- |
| <img src="assets/screenshots/BUDDY.jpeg" alt="Tela inicial MadBit32 com Buddy, clima e próximo evento" width="360"> | <img src="assets/screenshots/clima.jpeg" alt="Previsão do tempo atual e para cinco dias" width="360"> |

| Spotify | Calendário |
| --- | --- |
| <img src="assets/screenshots/tela-spotify.jpeg" alt="Tela de reprodução do Spotify" width="360"> | <img src="assets/screenshots/calendario.jpeg" alt="Calendário mensal no Cardputer" width="360"> |

| Pomodoro | Afinador |
| --- | --- |
| <img src="assets/screenshots/Pomodoro.jpeg" alt="Aplicativo Pomodoro Brutal" width="360"> | <img src="assets/screenshots/afinador.jpeg" alt="Afinador cromático" width="360"> |

| Oráculo do Rock | Conquistas |
| --- | --- |
| <img src="assets/screenshots/Oraculo.jpeg" alt="Aplicativo Oráculo do Rock" width="360"> | <img src="assets/screenshots/status-xp.jpeg" alt="Conquistas e progresso do Buddy" width="360"> |

## Hardware e plataforma

- Placa: M5Stack Cardputer V1, com ESP32-S3 e 8 MB de flash.
- Tela: 240 × 135 pixels.
- Framework: Arduino, gerenciado pelo PlatformIO.
- Microfone e alto-falante integrados; USB CDC disponível para monitor serial durante a execução do firmware.

O alvo de compilação está configurado em `platformio.ini` como `m5stack-cardputer`.

## Início rápido: clonar e compilar

É possível compilar e gravar o firmware sem configurar Google Agenda ou Spotify. Sem os arquivos de credenciais opcionais, o restante do firmware funciona; a integração correspondente mostra que falta configuração.

1. Instale o [Git](https://git-scm.com/), o [Python 3](https://www.python.org/downloads/) e o [PlatformIO Core](https://platformio.org/install/cli), ou use o VS Code com a extensão PlatformIO IDE.
2. Clone o repositório e entre na pasta:

   ```bash
   git clone https://github.com/Juliocardosod/MadBit32.git
   cd MadBit32
   ```

3. Compile para o Cardputer V1:

   ```bash
   pio run -e esp32s3
   ```

   O arquivo gerado fica em `.pio/build/esp32s3/firmware.bin`.
   O script de pós-build interrompe a compilação se o binário atingir 2.000.000 bytes, para manter espaço para uso com o M5Launcher.

4. Para gravar, conecte o Cardputer por USB e execute:

   ```bash
   pio run -e esp32s3 --target upload
   ```

   A primeira gravação pode exigir que o Cardputer entre manualmente no modo de download. Depois, o PlatformIO tenta reiniciá-lo automaticamente para os uploads.

5. Para configurar Wi-Fi no dispositivo, abra **Menu > Configurações > Rede**. Agenda e Spotify são integrações opcionais e têm configuração própria abaixo.

O projeto usa o alvo PlatformIO `esp32s3`, placa `m5stack-cardputer`, framework Arduino e as dependências declaradas em `platformio.ini`; o PlatformIO as baixa durante a primeira compilação. Os logs de depuração estão desativados, então o monitor serial pode permanecer sem texto.

## Funcionalidades

### Buddy e painel

- Buddy verde com a face preenchida por padrão; as expressões irônicas originais são o padrão.
- Reações a carinho, interação, bateria, horário, clima, conectividade, agenda, ruído e aplicativos.
- Controles de rotinas em **Menu > Configurações > Rotinas** para ativar/desativar reações a ruído, avisos de clima e Agenda, saudações por horário, alertas de conexão, comportamento ocioso do Buddy e avisos de bateria. As preferências ficam salvas no dispositivo.
- Frases DEV/Rock e sons curtos de notificação. A captura do microfone é suspensa enquanto o som é reproduzido.
- Cor do Buddy configurável no menu.
- Launcher organizado em **Apps**, **Sistema** e **Painéis**. A lista Apps abre todos os aplicativos diretamente, com ícones próprios e seleção rolável.
- Interface escura padronizada com aparência de smartwatch e quatro temas rápidos: Rock/Verde, Cyber/Ciano, Ember/Laranja e Forest/Lima. A face do Buddy fica preenchida.
- Carrossel horizontal com cinco telas, nesta ordem: Buddy, previsão do tempo, eventos de hoje, Spotify e tarefas. Eventos e Spotify também estão em **Painéis**; tarefas e Spotify também aparecem na lista **Apps**.
- Previsão do tempo em tela própria: condições atuais em destaque, animações simples para chuva e neve e máximas/mínimas para cinco dias. O Buddy não aparece nessa tela.
- Aplicativo **Calendário** em **Apps**, com navegação por mês, dia e semana; dias com eventos recebem um marcador e `ENTER` abre os eventos da data selecionada.
- Próximo evento (ou evento em andamento) visível no centro da barra superior da tela inicial.
- Tela de boot MadBit32 com waveform e progresso de inicialização.

### Áudio e produtividade

- Monitor de ruído pelo microfone integrado, com classificação de silêncio e barulho, gráfico de nível e reações locais. Não grava áudio.
- A classificação usa histerese: considera silêncio até 1/4 do nível RMS de referência e entra em barulho a partir de 2/4; duas leituras consecutivas confirmam a mudança.
- Afinador cromático monofônico. Ao usá-lo, o monitor de ruído pausa para liberar o microfone.
- Pomodoro Brutal com ciclos de foco de 25 minutos e pausa de 5 minutos.
- Oráculo do Rock, lista de tarefas com até 20 itens e rolagem, eventos de hoje e QR code do repositório GitHub.
- Controle infravermelho para TVs Samsung, LG, Sony, Philips e Panasonic. O perfil LG usa códigos NEC de 32 bits comuns a muitos controles da marca.
- Tela Spotify no carrossel com faixa atual, artista, capa e controles pela Web API. Requer Spotify Premium e um dispositivo ativo no Spotify Connect para controlar a reprodução.
- Na tela inicial, artista e faixa alternam com frases musicais. O título do evento fica na barra superior; cada nova faixa em reprodução provoca uma reação musical do Buddy.
- Tela de status com diagnóstico do dispositivo e versão do firmware, nível e XP, métricas por ação e conquistas. O XP pode vir de carinho, ciclos Pomodoro concluídos, tarefas concluídas, notas acertadas no afinador e faixas Spotify novas em reprodução, com recompensa musical de 2 XP e intervalo de dez minutos.
- XP, nível, contagens por ação e conquistas são gravados no cartão microSD em `/MadBit32/buddy_stats.json`. O arquivo inclui uma assinatura HMAC-SHA256 com chave fixa no firmware, então a validação continua funcionando se a NVS for apagada. Alterações manuais no arquivo são rejeitadas e o firmware usa o progresso da NVS como fallback. Isso só dificulta adulterações casuais: como a chave acompanha o firmware, alguém com acesso ao código/binário pode extraí-la e recalcular a assinatura. A cor e o estilo da face do Buddy também são copiados para `/MadBit32/buddy_settings.json` e restaurados se as respectivas preferências da NVS não existirem. A montagem reconhece volumes FAT32 em partições GPT sem alterar a tabela do cartão. Insira um cartão microSD para manter o progresso e essas preferências quando a memória interna for apagada.
- A lista de tarefas e seu estado concluído são mantidos na NVS e também em `/MadBit32/buddy_tasks.json`; se as tarefas não estiverem na NVS, o firmware restaura a cópia do cartão.
- Diagnóstico de rede e relógio sincronizado por NTP quando há Wi-Fi.
- Sincronizações de Spotify, clima e Agenda/Calendário são executadas em segundo plano; a interface continua lendo teclas enquanto aguarda respostas. A busca de redes Wi-Fi também é assíncrona.

### Clima

O clima usa os serviços gratuitos da [Open-Meteo](https://open-meteo.com/), sem chave de API. Em **Menu > Configurações > Aplicativos > Clima**, escolha uma das dez cidades brasileiras ou digite uma cidade personalizada; o padrão é São Paulo, SP. Ative ou desative as consultas automáticas e os avisos em **Configurações > Rotinas > Avisos de clima**. A tela de previsão ainda pode ser aberta manualmente quando a rotina está desligada. Com a rotina ativa e Wi-Fi conectado, o firmware busca as condições atuais e a previsão diária de cinco dias, atualizando os dados a cada 15 minutos. A tela principal também mostra a temperatura e o ícone do clima.

### Wi-Fi e preferências do dispositivo

Em **Menu > Configurações > Rede**, busque as redes próximas, escolha uma e digite a senha. A busca ocorre em segundo plano; enquanto os resultados chegam, o loop principal continua processando a interface. O firmware guarda até cinco perfis nas preferências locais do ESP32 (NVS); ao iniciar, tenta as redes salvas na ordem exibida até encontrar uma disponível e volta a tentar periodicamente se perder a conexão. Uma rede adicionada ou conectada manualmente passa para o início da lista. Em **Redes salvas**, `ENTER` conecta e `R` remove um perfil. Se os cinco espaços estiverem ocupados, remova um perfil antes de salvar outra rede. As credenciais antigas de uma única rede são migradas para a lista na primeira inicialização desta versão. A senha aparece na tela enquanto é digitada. Em **Menu > Configurações > Sistema**, ajuste brilho, volume, cor do Buddy e tema. Os temas Rock/Verde, Cyber/Ciano, Ember/Laranja e Forest/Lima mantêm o fundo escuro; a face do Buddy fica sempre preenchida. Brilho, volume e tema ficam na NVS; a cor do Buddy também tem cópia no microSD. O LED RGB fica apagado fora do afinador e indica a afinação com brilho máximo; enquanto o afinador estiver aberto, o backlight também sobe ao máximo e volta ao valor configurado ao sair. No Cardputer v1.1, a placa pode não alimentar corretamente o LED RGB quando o backlight está abaixo de 100%. O Buddy pode usar nove cores: verde, ciano, amarelo, branco, azul, roxo, rosa, laranja e vermelho.

O **Controle remoto TV** usa o emissor infravermelho integrado do Cardputer. Escolha Samsung, LG, Sony, Philips ou Panasonic com `;`/`.`; use `,`/`/` para selecionar Power, volume, mute ou input e `ENTER` para enviar. Para LG, o firmware envia códigos NEC de 32 bits usados por muitos controles da marca; alguns modelos podem exigir códigos próprios.

### Google Agenda

Cada instalação deve usar seu próprio projeto Apps Script, sua chave e seu arquivo local de credenciais. O firmware consulta eventos por um Web App executado na conta Google do proprietário do script; ele não recebe a senha da conta. O endpoint do projeto consulta agendas próprias e agendas às quais essa conta tenha acesso, inclusive agendas compartilhadas. Uma agenda compartilhada precisa estar adicionada à conta que autorizou o script. Veja também os guias oficiais do Google para [Web Apps](https://developers.google.com/apps-script/guides/web) e [propriedades do script](https://developers.google.com/apps-script/guides/properties).

1. Abra [script.google.com](https://script.google.com/), crie um projeto e substitua o conteúdo de `Code.gs` pelo arquivo [`google_calendar/Code.gs`](google_calendar/Code.gs) deste repositório. Salve o projeto. Ele oferece a consulta diária v3 para os avisos e as consultas v4 de resumo mensal e eventos por data para o aplicativo Calendário.
2. Em **Project Settings > Script properties**, adicione a propriedade `CALENDAR_DEVICE_KEY` com uma chave longa e aleatória. Guarde essa chave: será usada também no Cardputer.
3. No editor, selecione `authorizeCalendar` e clique em **Run**. Na primeira execução, aceite a solicitação de acesso às agendas. A função informa quantas agendas a conta consegue acessar.
4. Selecione **Deploy > New deployment > Web app**. Configure **Execute as** como sua conta (**Me**) e **Who has access** como **Anyone**; esse acesso público é necessário para o dispositivo chamar o endpoint sem login Google. Clique em **Deploy**, autorize a implantação se solicitado e copie a URL terminada em `/exec`.
5. Na pasta do repositório, crie o arquivo local a partir do modelo:

   ```bash
   cp include/GoogleCalendarCredentials.example.h include/GoogleCalendarCredentials.h
   ```

   No Windows PowerShell, use `Copy-Item include/GoogleCalendarCredentials.example.h include/GoogleCalendarCredentials.h`. Edite o novo arquivo: coloque a URL `/exec` em `GOOGLE_CALENDAR_ENDPOINT` e a mesma chave do passo 2 em `GOOGLE_CALENDAR_KEY`. Não coloque aspas extras dentro dos valores.

6. Compile e grave o firmware seguindo o início rápido. No Cardputer, conecte-o ao Wi-Fi em **Menu > Configurações > Rede**. Ative ou desative avisos em **Menu > Configurações > Rotinas > Avisos da Agenda** e ajuste o intervalo de 1 a 60 minutos em **Menu > Configurações > Aplicativos > Google Agenda**. Os eventos do dia aparecem no carrossel enquanto os avisos estão ativos. O aplicativo **Calendário** consulta mês e dia sob demanda, mesmo com os avisos desativados.

Se você alterar `Code.gs`, atualize a implantação existente em **Deploy > Manage deployments > Edit** e selecione uma nova versão antes de clicar em **Deploy**. Salvar o código no editor, sozinho, não atualiza a versão publicada do Web App.

`GoogleCalendarCredentials.h` é ignorado pelo Git e incluído no firmware. **Não publique esse arquivo nem distribua um binário compilado com sua chave:** os valores embutidos podem ser extraídos do firmware. O endpoint é acessível pela internet e a chave atua como segredo de acesso. Use uma chave longa, aleatória e exclusiva para cada implantação; ela é enviada como parâmetro de consulta por HTTPS. Regenere-a se for exposta. Como o Web App executa na conta proprietária, conceda acesso somente às agendas que você aceita disponibilizar por esse endpoint. A integração não depende do cartão SD.

#### Diagnóstico da Agenda

- **Falta arquivo credencial Agenda:** confirme que criou `include/GoogleCalendarCredentials.h` com o nome exato e recompilou.
- **Apps Script: unauthorized:** a chave no cabeçalho não corresponde a `CALENDAR_DEVICE_KEY` nas propriedades do projeto, ou a propriedade está ausente.
- **Atualize e reimplante Code.gs:** atualize o deployment para uma nova versão e confirme que o firmware usa a URL terminada em `/exec`.
- **Agenda sincronizada, mas sem eventos:** confirme que os eventos estão nas agendas acessíveis à conta Google usada pelo script e que o Cardputer tem Wi-Fi e horário sincronizado.

### Spotify

Cada pessoa deve criar seu próprio app Spotify e autorizar sua própria conta. Não use nem compartilhe o Client ID/refresh token de outra pessoa. O firmware usa OAuth PKCE, sem Client Secret. Consulte os guias oficiais de [PKCE](https://developer.spotify.com/documentation/web-api/tutorials/code-pkce-flow), [Redirect URI](https://developer.spotify.com/documentation/web-api/concepts/redirect_uri), [permissões (scopes)](https://developer.spotify.com/documentation/web-api/concepts/scopes) e [modo de desenvolvimento e limites](https://developer.spotify.com/documentation/web-api/concepts/quota-modes).

1. Entre no [Spotify Developer Dashboard](https://developer.spotify.com/dashboard/) com a conta que usará no dispositivo e crie um app.
2. Abra as configurações do app e adicione exatamente este Redirect URI: `http://127.0.0.1:8888/callback`. O endereço deve ser IPv4 explícito (`127.0.0.1`), não `localhost`, e precisa corresponder ao URI usado pelo script.
3. Copie o **Client ID** do app. No computador com navegador, execute o autorizador na raiz do repositório:

   ```bash
   python3 scripts/spotify_auth.py
   ```

   No Windows, também pode usar `py -3 scripts/spotify_auth.py`. O script usa apenas a biblioteca padrão do Python: ele abre o navegador para pedir os escopos `user-read-playback-state` e `user-modify-playback-state`, recebe o retorno local na porta `8888` e grava `include/SpotifyCredentials.h` com o Client ID e o refresh token. Informe o Client ID quando solicitado. Mantenha o script rodando até o navegador confirmar a autorização. Se a porta `8888` já estiver ocupada, encerre o programa que a utiliza e tente novamente.

4. Compile e grave o firmware. Isso é necessário também depois de executar novamente o script, pois as credenciais são incluídas na compilação. Conecte o Cardputer ao Wi-Fi, comece a tocar uma faixa em algum dispositivo Spotify Connect ativo e navegue com `←`/`→` até a tela Spotify. Use `ENTER` para play/pause, `;`/`.` para faixa anterior/próxima e `R` para atualizar.

Apps recém-criados ficam em modo de desenvolvimento: atualmente o proprietário precisa ter Spotify Premium e pode autorizar até cinco usuários; outras contas precisam ser adicionadas na lista de usuários do app no Dashboard. Os controles de reprodução também exigem Premium e um dispositivo Spotify Connect ativo. Esses limites são definidos pelo Spotify e podem mudar. Cada colaborador que quiser testar deve criar seu próprio app ou ser autorizado pelo proprietário, sem compartilhar refresh tokens.

`include/SpotifyCredentials.h` é criado pelo script e ignorado pelo Git. O refresh token permite acessar a conta autorizada; nunca publique esse arquivo nem distribua firmware compilado com credenciais pessoais. Para compilar sem configurar Spotify, não crie esse arquivo: a tela mostrará **Configure o Spotify**.

#### Diagnóstico do Spotify

- **Configure o Spotify / Configure SpotifyCredentials.h:** execute `scripts/spotify_auth.py` e confirme que o arquivo gerado está em `include/SpotifyCredentials.h` antes de recompilar.
- **Erro ao redirecionar ou aguardar autorização:** confira se o Redirect URI cadastrado é exatamente `http://127.0.0.1:8888/callback`, se o navegador está no mesmo computador que executa o script e se a porta `8888` está livre.
- **Spotify HTTP 403 / Spotify Premium necessário:** confira Premium, autorização da conta e, em modo de desenvolvimento, a lista de usuários autorizados do app.
- **Spotify HTTP 404 / Abra o Spotify em um dispositivo:** inicie uma reprodução em um dispositivo Spotify Connect ativo e atualize a tela.
- **Spotify: reautorize:** o refresh token expirou ou foi revogado. O Spotify passou a exigir nova autorização a cada seis meses; execute `scripts/spotify_auth.py`, recompile e grave o firmware. O firmware também persiste um refresh token substituto caso o Spotify o envie durante a renovação.
- **OAuth Spotify HTTP 400:** confira a autorização; o refresh token expirado/revogado agora aparece como **Spotify: reautorize**. Outros erros HTTP podem ser temporários.
- **Spotify JSON: NoMemory / InvalidInput:** indica falha ao interpretar a resposta, diferente de expiração OAuth. A resposta é filtrada para reduzir o uso de memória; se o erro persistir no firmware mais recente, confira a conexão e a resposta da API. `InvalidInput` também pode indicar resposta vazia ou inesperada.
- **Nada tocando:** o app está autorizado, mas não há faixa ativa para exibir.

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
| Controle remoto TV | `;` / `.` escolhem marca; `,` / `/` escolhem comando; `ENTER` envia IR |
| `ESC` ou tecla `` ` `` | Voltar |
| `S` ou `TAB` | Abrir o status |
| Botão lateral G0 | Fazer carinho; pressão longa ou toque duplo intensifica a reação |
| `R I F F` na tela do Buddy | Atalho para uma reação musical |

As teclas de pontuação indicadas correspondem às teclas que exibem as setas na camada Fn do teclado do Cardputer.

## Detalhes de compilação e USB

O perfil usa o modo de hardware USB Serial/JTAG (`ARDUINO_USB_MODE=1`) e mantém o USB CDC ativo desde a inicialização (`ARDUINO_USB_CDC_ON_BOOT=1`), mas os logs de depuração estão desligados. O upload usa os resets `usb-reset` e `watchdog-reset` para entrar e sair do bootloader sem pressionar G0. A primeira gravação com esse modo pode exigir entrada manual no modo de download para substituir o firmware anterior; depois, o PlatformIO tenta reiniciar o ESP32-S3 antes e depois da gravação. O firmware não alterna para armazenamento USB em massa. Para notas de hardware e áudio, consulte os comentários em `src/main.cpp`, `include/PdmMicCapture.h` e `include/personality/ArpeggioPlayer.h`.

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
assets/            Expressões do Buddy e capturas das telas do dispositivo
```

## Versões, changelog e Releases

O arquivo `VERSION` é a versão SemVer vigente; esta branch prepara a versão **1.2.0**. **Cada PR destinado à `main` deve avançar a versão e acrescentar uma seção correspondente em `CHANGELOG.md`**; o check “Versão e changelog / validar” confere os dois requisitos.

- Correção ou documentação: incremento `patch` (por exemplo, `0.1.0` → `0.1.1`).
- Funcionalidade compatível: incremento `minor` (por exemplo, `0.1.0` → `0.2.0`).
- Mudança incompatível: incremento `major` (por exemplo, `1.0.0` → `2.0.0`).

Quando a mudança de `VERSION` chega à `main`, o GitHub Actions cria a tag `vX.Y.Z` e uma GitHub Release com notas geradas a partir dos PRs. Esta etapa publica a versão e suas notas; **não anexa um binário do firmware**. Para impedir merges sem a validação, configure as regras da branch `main` para exigir o check “Versão e changelog / validar”.

A versão `0.1.0` foi a primeira Release gerenciada, com a tela de previsão do tempo. A versão `0.2.0` adicionou o carrossel de tarefas e eventos de hoje; a `0.3.0` trouxe o aplicativo Calendário; a `0.4.0`, o gerenciamento de várias redes Wi-Fi; a `0.5.0`, os controles centralizados de rotinas; a `0.5.1` e `0.5.2`, melhorias no afinador e na aparência do Buddy; a `0.6.0`, eventos de agendas compartilhadas; e a `0.7.0`, a serial USB durante o uso normal. A versão `0.7.1` adicionou um controlador determinístico de humor; `0.8.0` adicionou a tela Spotify ao carrossel; `1.0.0` adicionou QR code e persistência de progresso no microSD; `1.1.0` moveu sincronizações de rede para processamento em segundo plano; `1.1.1` reduziu o uso de memória do Spotify e definiu a face preenchida como padrão; `1.1.2` ativou a validação TLS; e `1.2.0` atualiza o launcher, a interface dos apps, os temas, o controle infravermelho e a experiência de boot. As PRs anteriores à `0.1.0` estão registradas no changelog como histórico sem tags ou Releases.

## Forks e contribuições

O projeto foi preparado para forks: você pode criar sua cópia, modificar o código e redistribuí-lo sob os termos da licença MIT. Consulte [CONTRIBUTING.md](CONTRIBUTING.md) para compilar e enviar alterações. Cada PR destinado à `main` precisa atualizar `VERSION` e `CHANGELOG.md`, conforme a validação do repositório.

## Licença

O código e a documentação originais deste repositório são distribuídos sob a licença [MIT](LICENSE). As bibliotecas e outros materiais de terceiros mantêm seus próprios termos; confira os avisos de cada dependência antes de redistribuí-los.

## Segurança de credenciais

- Não inclua tokens, senhas ou chaves reais em commits, issues, logs ou exemplos.
- Os arquivos locais `include/GoogleCalendarCredentials.h`, `include/SpotifyCredentials.h` e `include/GitHubCredentials.local.h` são ignorados pelo Git; use os exemplos para configuração. Confirme que arquivos de credenciais não foram adicionados ao fork antes de publicar.
- Credenciais compiladas fazem parte do firmware e podem ser extraídas do binário. Gere firmware sem credenciais pessoais antes de distribuir; cada pessoa deve configurar suas próprias integrações.
- As senhas de Wi-Fi são armazenadas nas preferências locais do ESP32. Este projeto não configura criptografia de flash/NVS; proteja fisicamente o dispositivo se as credenciais forem sensíveis.
- As conexões HTTPS de Agenda, Calendário, clima e Spotify validam certificados usando o conjunto de CAs integrado ao ESP32; não desative essa validação para contornar erros de conexão.
- Veja [SECURITY.md](SECURITY.md) para reportar vulnerabilidades sem publicá-las em uma issue aberta.
