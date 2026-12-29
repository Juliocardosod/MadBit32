# Changelog

Este arquivo registra as alterações por versão. Cada PR para `main` deve atualizar `VERSION` e acrescentar sua própria seção aqui.

## [1.2.0]

### Adicionado

- Launcher com Apps, Sistema e Painéis; os apps ficam juntos em uma lista com ícones próprios.
- Controle infravermelho de TVs e seleção de cidades predefinidas ou personalizadas para o clima.
- Tela de boot MadBit32 e barra superior com descrição do evento atual ou próximo.

### Melhorado

- Menus e aplicativos padronizados com temas escuros e apresentação inspirada em smartwatch.
- Monitor de ruído reorganizado para separar estado, leitura, gráfico e contadores.
- Perfil LG do controle TV atualizado com códigos NEC de 32 bits usados por controles LG comuns.
- Galeria do README atualizada para as capturas atuais e removidos links para imagens excluídas.

## [1.1.2]

### Segurança

- Ativada a validação de certificados TLS nas consultas de Agenda, Calendário e clima.
- Documentados licença, contribuições e cuidados com credenciais e reportes de segurança.

## [1.1.1]

### Corrigido

- Reduzido o uso de memória ao analisar a resposta de reprodução do Spotify, filtrando os campos necessários para exibir faixa e capa.
- Logs seriais da capa do Spotify agora mostram somente falhas.
- Face preenchida do Buddy passa a ser o padrão quando não há preferência salva.

## [1.1.0]

### Melhorado

- Sincronizações de Spotify, clima, Agenda e Calendário passam a rodar em uma tarefa de rede em segundo plano, mantendo a leitura do teclado e a renderização responsivas.
- Comandos do Spotify são enfileirados durante uma sincronização em andamento.
- Renovação do Spotify informa quando a autorização precisa ser refeita e persiste refresh tokens substitutos no NVS.
- Resposta de reprodução do Spotify é analisada diretamente do fluxo HTTPS, com diagnóstico do erro de JSON.
- Busca de redes Wi-Fi usa varredura assíncrona.

## [1.0.0]

### Adicionado

- Opção no menu para exibir o QR code do repositório GitHub.
- Persistência de XP, nível, estatísticas e conquistas em `/MadBit32/buddy_stats.json` no microSD, com cópia de compatibilidade na NVS.
- Contadores de amostras capturadas e falhas visíveis no monitor de ruído.

### Alterado

- Desativados logs de depuração e aplicadas opções de otimização de tamanho ao firmware.
- Documentados no README o QR code, a persistência no cartão e a remoção dos recursos BLE.

### Removido

- Scanner BLE e teclado HID Bluetooth, incluindo a dependência NimBLE.

## [0.8.0]

### Adicionado

- Tela Spotify no carrossel e na mensagem da Home, com capa, faixa atual, controles, reações e XP por novas faixas via Web API e OAuth PKCE.
- Reduzida a recompensa musical para 2 XP, com intervalo de dez minutos entre ganhos.
- Lista de tarefas ampliada para 20 itens, com rolagem da seleção em cinco linhas visíveis.

## [0.7.1]

### Adicionado

- Controlador determinístico de humor combina foco, ruído, conclusão de foco/afinação, conectividade, clima e lembretes da Agenda para escolher reações do Buddy.

## [0.7.0]

### Alterado

- Removido o acesso ao microSD como armazenamento USB para manter o USB CDC disponível para comunicação serial durante a execução normal.
- Upload via USB Serial/JTAG configurado para entrar e sair do bootloader automaticamente, sem pressionar G0.
- Corrigido o override de build que removia o modo de hardware USB Serial/JTAG do firmware.

## [0.6.0]

### Melhorado

- Issue #18: integração da Google Agenda reúne eventos das agendas próprias ou inscritas, incluindo agendas compartilhadas, nos avisos do dia, detalhes por data e marcadores mensais.
- Eventos de várias agendas são ordenados por horário antes do limite de 16 itens exibidos.

## [0.5.2]

### Melhorado

- Issue #4: monitor de ruído mostra estado e nível relativo; RMS bruto e contadores técnicos de falhas e reinícios saíram da tela principal do app.
- Indicadores do carrossel ficam no mesmo ponto das telas de clima, eventos e tarefas; a tela do Buddy não exibe contador.
- LED RGB fica reservado ao afinador, com brilho máximo e cores para indicar a afinação; o brilho da tela sobe temporariamente ao máximo durante o uso e volta ao valor configurado ao sair.
- A cor do Buddy pode ser escolhida entre nove opções, mantendo verde como padrão.
- Estilo do Buddy pode alternar entre contorno e preenchimento na cor selecionada, com detalhes em preto.

## [0.5.1]

### Corrigido

- Afinador passa a capturar PDM em 16 kHz, na faixa recomendada para o PCM do ESP32-S3, e analisa uma janela maior para reconhecer notas graves.
- Detector de frequência agora é testável no host e cobre notas entre 30 Hz e 1 kHz.

## [0.5.0]

### Adicionado

- Tela central de Rotinas para ativar ou desativar reações a ruído, avisos de clima e Agenda, saudações por horário, alertas de conexão, comportamento ocioso do Buddy e avisos de bateria.
- Preferências das rotinas salvas no dispositivo, com migração automática da configuração anterior da Agenda.

### Alterado

- Aplicativo Calendário movido para perto do início do menu; seus dados sob demanda continuam disponíveis mesmo com os avisos da Agenda desativados.
- Ajuste do intervalo da Agenda separado da opção de ativar ou desativar sua rotina.
- Telas do carrossel reorganizadas para Buddy, clima, eventos de hoje e tarefas.
- Versão do firmware exibida no diagnóstico de status, lida do arquivo `VERSION` durante a compilação; a leitura RMS foi removida dessa tela.

## [0.4.0]

### Adicionado

- Armazenamento de até cinco perfis Wi-Fi e tela para conectar, priorizar e remover redes salvas.
- Tentativas automáticas em sequência entre redes conhecidas, com migração da configuração antiga de rede única.

## [0.3.0]

### Adicionado

- Aplicativo Calendário no menu, com navegação por mês, dia e semana.
- Dias com eventos destacados no calendário mensal e consulta dos eventos do dia selecionado.
- API v4 do Apps Script para resumos mensais e detalhes por data, preservando a API v3 usada pelos avisos diários.

## [0.2.0]

### Adicionado

- Telas de tarefas e eventos de hoje no carrossel horizontal, após Buddy e previsão do tempo.
- Indicadores de posição e atalhos de navegação nas telas do carrossel.

### Alterado

- Removidos os acessos a tarefas e eventos de hoje do menu principal; as tarefas agora são carregadas durante a inicialização.

## [0.1.0] — PR #8

### Adicionado

- Tela dedicada de previsão do tempo, com condições atuais e previsão para cinco dias.
- Navegação horizontal entre a tela do Buddy e a previsão.
- Verificação de versão e changelog em PRs e criação automática de tag e GitHub Release após merge na `main`.

### Alterado

- README reorganizado para refletir os recursos atuais, configuração, controles e segurança das credenciais.

## Histórico anterior ao versionamento

As PRs abaixo foram integradas antes da adoção de tags e Releases; por isso não recebem números de versão retroativos.

- [PR #7](https://github.com/Juliocardosod/MadBit32/pull/7): separação das credenciais da Google Agenda em arquivo local ignorado pelo Git, com exemplo para configuração.
- [PR #2](https://github.com/Juliocardosod/MadBit32/pull/2): tela de status de XP, métricas de ações e conquistas com recompensas progressivas.
- [PR #1](https://github.com/Juliocardosod/MadBit32/pull/1): ajuste dos limiares de ruído e ciclo de expressões irônicas usando os rostos originais.
