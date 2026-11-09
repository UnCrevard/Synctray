# Syncthing Tray (Win32 MinGW64 en C)

Application native Windows ultra-légère écrite en C pur (C99), sans aucune dépendance externe (ne nécessite aucun runtime, aucun Qt, aucun Electron, ni curl). Utilise uniquement les bibliothèques système natives de Windows : `wininet.dll`, `user32.dll`, `shell32.dll`, `gdi32.dll`, `comctl32.dll`.

## Fonctionnalités

- **Surveillance permanente en temps réel** :
  - Flux `/rest/events` (long-polling) pour détecter instantanément l'arrivée de nouveaux fichiers ou les changements d'état.
  - Sondage régulier des débits d'envoi et de réception (`/rest/system/connections`) et de l'état des dossiers.
- **Icône dans la zone de notification (System Tray)** :
  - Repos (Idle) : Coche verte / bleue
  - Synchronisation en cours : Ambre avec débits en infobulle
  - Problème / Erreur : Badge rouge d'alerte
  - En pause : Badge gris
- **Infobulles Windows natives (Balloons)** :
  - Notification automatique à chaque nouveau fichier synchronisé (nom du fichier et dossier source).
  - Alerte immédiate en cas de conflit ou de problème de synchronisation.
- **Panneau volant léger au clic simple** :
  - S'affiche exactement au-dessus de l'icône de la barre des tâches.
  - Débits en direct (Mo/s, Ko/s).
  - Bouton de pause / reprise en un clic.
  - Liste des dossiers surveillés avec barres de progression.
  - Historique des derniers fichiers synchronisés avec horodatage.
  - Rendu fluide sans scintillement (Double-Buffering GDI).
- **Configuration par fichier `config.ini`** :
  - Situé à la racine du dossier de l'exécutable.
  - URL personnalisable (locale ou distante).
  - Clé API Syncthing.
  - Options d'activation des alertes et temporisations.

## Compilation

### Avec le script batch sous Windows :
Double-cliquez simplement sur `build.bat` (ou lancez-le dans cmd).

### Avec Make (MSYS2, w64devkit, WinLibs ou Linux cross-compile) :
```bash
make
```

### Ligne de commande manuelle :
```bash
windres -i resource.rc -o resource.o
gcc -mwindows -O2 -s -o syncthing_tray.exe main.c config.c syncthing_api.c tray.c ui_flyout.c resource.o -lwininet -lcomctl32 -lgdi32 -luser32 -lshell32
```

## Utilisation

1. Copiez `syncthing_tray.exe` et `config.ini` dans le même dossier.
2. Ouvrez `config.ini` et renseignez votre clé API Syncthing (`api_key=...`).
3. Lancez `syncthing_tray.exe`.
4. L'icône apparaît dans la barre des tâches :
   - **Clic gauche simple** : Ouvre / ferme le panneau volant d'informations.
   - **Clic droit** : Ouvre le menu contextuel (Accès Web UI, Pause/Reprise, Recharger config, Quitter).
