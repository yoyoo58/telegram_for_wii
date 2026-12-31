# Wiilegram

Homebrew **Nintendo Wii (TUI)** et backend **Python / Telethon** pour envoyer un message fixe (`"hello from wii"`) à un destinataire Telegram sélectionné depuis la console, via un pont HTTP sur ton réseau local (LAN).

## Structure du dépôt

```text
wiilegram/
├── README.md
├── LICENSE
├── client/
│   ├── Makefile
│   ├── meta.xml
│   └── src/
│       ├── main.c          # Boucle TUI v0.1.0 + Wiimote
│       ├── net_client.h    # Structures WiiDialog & prototypes réseau
│       └── net_client.c    # net_get_ip, net_get_dialogs, POST /api/send
└── server/
    └── server.py
    └── work.py
```

## Comment preparer

- Dabord il faut cloner le depot et aller a ca racine

```sh
git clone <url-du-depot>
cd wiilegram
```

**- Server :**
```sh
cd server
python -m venv venv
source ./venv/bin/activate
pip install telethon
python server.py
```
**remarque :** sur linux il est possible de remplacer **python** par **python3** si une erreur ce produit

**- Client :**
- avant de compiler le homebrew veuiller modifier le fichier **client/src/net_client.h** et remplacer la ligne
```c
#define SERVER_IP   "192.168.100.48"
```
par l'adresse IPv4 locale de la machine qui fait tourner `server.py` (ex. `192.168.1.50`).

- pour cela il faut deja telecharger devkitpro et devkitPPC puis suivre le tuto suivant
```sh
cd client
make
```
- le homebrew pret sera dans **client/dist** puis que de copier sans contenu dans **sd:/apps/wiilegram/**

## Limites

 Ce project n est que une **Alpha** donc les bugs sont toujours possibles :
- **IP du serveur :** SERVER_IP est codée en dur côté client ; la Wii et le PC doivent être sur le même LAN.
- **Texte fixe :** le message envoyé reste figé sur "hello from wii".
- **Encodage TUI :** les caractères non ASCII (ex. arabe, emojis) peuvent être filtrés ou remplacés dans console_init ou un melange de caractere.

## Controles
| Bouton | Action |
| :---: | :---: |
| Haut / Bas | (D-Pad),Choisir le destinataire |
| A | "Envoyer ""hello from wii"" (POST /api/send)" |
| 1 | Rafraîchir l'IP Wii et la liste des dialogs (GET /api/dialogs) |
| HOME | Quitter |