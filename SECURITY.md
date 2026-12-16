# Política de segurança

## Reportar uma vulnerabilidade

Não publique vulnerabilidades, tokens, senhas ou dados pessoais em issues ou pull requests públicos. Use o recurso **Report a vulnerability** na aba **Security** deste repositório para enviar um relato privado. Se o recurso não estiver disponível, contate o mantenedor em particular pelo perfil do GitHub e não abra um relato público antes de combinar a divulgação.

Inclua, quando possível, a versão ou commit afetado, o hardware e a configuração relevantes, o impacto observado e passos mínimos para reproduzir o problema. Remova credenciais e dados pessoais de capturas, logs e exemplos.

## Escopo

Esta política cobre o firmware, os scripts e a integração do MadBit32. Serviços externos, bibliotecas e a plataforma ESP32 têm seus próprios processos de segurança; relate problemas nesses componentes aos respectivos mantenedores também.

Credenciais incorporadas ao firmware podem ser extraídas do binário. Para uma exposição de chave ou token, revogue ou regenere a credencial no serviço correspondente; remover o arquivo de um commit futuro não invalida cópias já distribuídas.
