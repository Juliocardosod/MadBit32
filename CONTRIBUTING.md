# Contribuindo

Pull requests e forks são bem-vindos.

## Preparar o ambiente

1. Faça um fork e clone o seu fork:

   ```bash
   git clone https://github.com/SEU_USUARIO/MadBit32.git
   cd MadBit32
   ```

2. Instale Git, Python 3 e PlatformIO Core, ou use a extensão PlatformIO IDE para VS Code.
3. Crie uma branch para a alteração:

   ```bash
   git switch -c minha-alteracao
   ```

## Antes de enviar um pull request

- Compile o firmware com `pio run -e esp32s3`.
- Atualize `VERSION` usando SemVer e adicione uma seção correspondente em `CHANGELOG.md`. O workflow valida esses arquivos em PRs para `main`.
- Descreva o problema, a solução e as verificações realizadas no PR.
- Não inclua credenciais, tokens, senhas ou firmware compilado com credenciais pessoais.

## Licença

As contribuições ao projeto são disponibilizadas sob os termos da licença MIT deste repositório.
