# Changelog

Este arquivo registra as alterações por versão. Cada PR para `main` deve atualizar `VERSION` e acrescentar sua própria seção aqui.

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
