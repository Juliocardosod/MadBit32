#ifndef MADBIT_SPOTIFY_CREDENTIALS_H
#define MADBIT_SPOTIFY_CREDENTIALS_H

#define MADBIT_SPOTIFY_CREDENTIALS_INCLUDED

// Configuracao:
// 1. Crie um app no Spotify Developer Dashboard e cadastre o Redirect URI:
//    http://127.0.0.1:8888/callback
// 2. Execute python3 scripts/spotify_auth.py na raiz do projeto, informe o
//    Client ID e autorize o acesso no navegador.
// 3. O script gera SpotifyCredentials.h com o Client ID e o refresh token.
//    Esse arquivo e ignorado pelo Git; nao publique o arquivo nem o firmware.
// Este exemplo serve como modelo; nao substitua o arquivo gerado pelo script.
static const char MADBIT_SPOTIFY_CLIENT_ID[] = "SEU_CLIENT_ID";
static const char MADBIT_SPOTIFY_REFRESH_TOKEN[] = "SEU_REFRESH_TOKEN";

#endif