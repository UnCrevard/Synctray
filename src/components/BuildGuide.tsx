import React, { useState } from 'react';
import { Terminal, Check, Copy, Package, Cpu, ArrowRight, ShieldCheck, Download } from 'lucide-react';
import { downloadProjectZip } from '../utils/zipExporter';

interface BuildGuideProps {
  apiKey?: string;
  url?: string;
}

export const BuildGuide: React.FC<BuildGuideProps> = ({ apiKey, url }) => {
  const [copiedCmd, setCopiedCmd] = useState<string | null>(null);
  const [downloading, setDownloading] = useState(false);

  const handleCopyCmd = (text: string, id: string) => {
    navigator.clipboard.writeText(text);
    setCopiedCmd(id);
    setTimeout(() => setCopiedCmd(null), 2000);
  };

  const handleZipDownload = async () => {
    setDownloading(true);
    try {
      await downloadProjectZip(apiKey, url);
    } finally {
      setDownloading(false);
    }
  };

  return (
    <div className="w-full rounded-2xl border border-slate-800 bg-slate-950/80 backdrop-blur-md overflow-hidden shadow-2xl p-6">
      <div className="flex flex-wrap items-center justify-between gap-4 pb-5 border-b border-slate-800/80">
        <div>
          <h2 className="text-base font-semibold text-slate-100 flex items-center gap-2">
            <Terminal className="w-4 h-4 text-purple-400" />
            Guide de Compilation MinGW64 & Déploiement Windows
          </h2>
          <p className="text-xs text-slate-400 mt-0.5">
            Instructions pas à pas pour compiler et exécuter le binaire `syncthing_tray.exe` sous Windows
          </p>
        </div>

        <button
          onClick={handleZipDownload}
          disabled={downloading}
          className="flex items-center gap-2 px-4 py-2 text-xs font-semibold bg-blue-600 hover:bg-blue-500 text-white rounded-lg transition-all cursor-pointer shadow-md active:scale-[0.98]"
        >
          <Download className="w-4 h-4" />
          <span>{downloading ? 'Génération du ZIP...' : 'Télécharger le Projet Complet (.ZIP)'}</span>
        </button>
      </div>

      <div className="grid grid-cols-1 md:grid-cols-3 gap-6 mt-6">
        {/* Méthode 1 : One-Click Batch sous Windows */}
        <div className="p-4 bg-slate-900/60 border border-slate-800/80 rounded-xl flex flex-col justify-between">
          <div>
            <div className="flex items-center gap-2 text-xs font-bold text-emerald-400">
              <span className="w-5 h-5 rounded-full bg-emerald-500/20 flex items-center justify-center text-[11px]">
                1
              </span>
              <span>Double-clic sur build.bat (Recommandé)</span>
            </div>
            <p className="text-xs text-slate-400 mt-2 leading-relaxed">
              Le plus rapide si vous avez MinGW ou MSYS2 installé. Le script compile automatiquement le fichier de ressource et le binaire C.
            </p>
            <div className="mt-3 bg-slate-950 p-2.5 rounded-lg font-mono text-[11px] text-slate-300 border border-slate-800/80 flex items-center justify-between">
              <code>build.bat</code>
              <button
                onClick={() => handleCopyCmd('build.bat', 'bat')}
                className="text-slate-400 hover:text-white cursor-pointer"
              >
                {copiedCmd === 'bat' ? (
                  <Check className="w-3.5 h-3.5 text-emerald-400" />
                ) : (
                  <Copy className="w-3.5 h-3.5" />
                )}
              </button>
            </div>
          </div>
          <div className="mt-4 text-[11px] text-slate-500">
            Produit : <strong className="text-slate-300">syncthing_tray.exe</strong> (~95 Ko)
          </div>
        </div>

        {/* Méthode 2 : Ligne de commande GCC directe */}
        <div className="p-4 bg-slate-900/60 border border-slate-800/80 rounded-xl flex flex-col justify-between">
          <div>
            <div className="flex items-center gap-2 text-xs font-bold text-blue-400">
              <span className="w-5 h-5 rounded-full bg-blue-500/20 flex items-center justify-center text-[11px]">
                2
              </span>
              <span>Ligne de commande GCC MinGW</span>
            </div>
            <p className="text-xs text-slate-400 mt-2 leading-relaxed">
              Commande exacte utilisant uniquement les bibliothèques système natives de Windows :
            </p>
            <div className="mt-3 bg-slate-950 p-2.5 rounded-lg font-mono text-[10px] text-slate-300 border border-slate-800/80 relative group">
              <pre className="whitespace-pre-wrap break-all leading-tight">
{`windres -i resource.rc -o resource.o
gcc -mwindows -O2 -s -o syncthing_tray.exe main.c config.c syncthing_api.c tray.c ui_flyout.c resource.o -lwininet -lcomctl32 -lgdi32 -luser32 -lshell32`}
              </pre>
              <button
                onClick={() =>
                  handleCopyCmd(
                    'windres -i resource.rc -o resource.o && gcc -mwindows -O2 -s -o syncthing_tray.exe main.c config.c syncthing_api.c tray.c ui_flyout.c resource.o -lwininet -lcomctl32 -lgdi32 -luser32 -lshell32',
                    'gcc'
                  )
                }
                className="absolute top-2 right-2 text-slate-400 hover:text-white cursor-pointer"
              >
                {copiedCmd === 'gcc' ? (
                  <Check className="w-3.5 h-3.5 text-emerald-400" />
                ) : (
                  <Copy className="w-3.5 h-3.5" />
                )}
              </button>
            </div>
          </div>
          <div className="mt-4 text-[11px] text-slate-500">
            Drapeaux : <strong className="text-slate-300">-mwindows</strong> (aucun terminal noir au lancement)
          </div>
        </div>

        {/* Méthode 3 : Cross-compilation depuis Linux */}
        <div className="p-4 bg-slate-900/60 border border-slate-800/80 rounded-xl flex flex-col justify-between">
          <div>
            <div className="flex items-center gap-2 text-xs font-bold text-amber-400">
              <span className="w-5 h-5 rounded-full bg-amber-500/20 flex items-center justify-center text-[11px]">
                3
              </span>
              <span>Cross-Compilation (Linux vers Windows)</span>
            </div>
            <p className="text-xs text-slate-400 mt-2 leading-relaxed">
              Générez le `.exe` directement depuis Debian / Ubuntu ou Arch Linux pour l'envoyer sur vos machines Windows :
            </p>
            <div className="mt-3 bg-slate-950 p-2.5 rounded-lg font-mono text-[10px] text-slate-300 border border-slate-800/80 relative">
              <pre className="whitespace-pre-wrap break-all leading-tight">
{`sudo apt install gcc-mingw-w64
x86_64-w64-mingw32-windres -i resource.rc -o resource.o
x86_64-w64-mingw32-gcc -mwindows -O2 -s -o syncthing_tray.exe main.c config.c syncthing_api.c tray.c ui_flyout.c resource.o -lwininet -lcomctl32 -lgdi32 -luser32 -lshell32`}
              </pre>
              <button
                onClick={() =>
                  handleCopyCmd(
                    'x86_64-w64-mingw32-windres -i resource.rc -o resource.o && x86_64-w64-mingw32-gcc -mwindows -O2 -s -o syncthing_tray.exe main.c config.c syncthing_api.c tray.c ui_flyout.c resource.o -lwininet -lcomctl32 -lgdi32 -luser32 -lshell32',
                    'cross'
                  )
                }
                className="absolute top-2 right-2 text-slate-400 hover:text-white cursor-pointer"
              >
                {copiedCmd === 'cross' ? (
                  <Check className="w-3.5 h-3.5 text-emerald-400" />
                ) : (
                  <Copy className="w-3.5 h-3.5" />
                )}
              </button>
            </div>
          </div>
          <div className="mt-4 text-[11px] text-slate-500">
            Architecture cible : <strong className="text-slate-300">x86_64 (64-bit natif)</strong>
          </div>
        </div>
      </div>

      {/* Explication des bibliothèques système Win32 intégrées */}
      <div className="mt-6 p-4 bg-slate-900/40 border border-slate-800/80 rounded-xl">
        <h4 className="text-xs font-semibold text-slate-200 flex items-center gap-2 mb-2">
          <ShieldCheck className="w-4 h-4 text-emerald-400" />
          Pourquoi ce programme est 100% sans dépendance externe :
        </h4>
        <div className="grid grid-cols-1 sm:grid-cols-2 md:grid-cols-4 gap-3 text-xs text-slate-400">
          <div className="p-2.5 bg-slate-950/60 rounded-lg border border-slate-800/60">
            <strong className="text-slate-200 font-mono">wininet.dll</strong>
            <p className="text-[11px] mt-1">Gère le protocole HTTP/HTTPS et l'authentification X-API-Key sans curl.</p>
          </div>
          <div className="p-2.5 bg-slate-950/60 rounded-lg border border-slate-800/60">
            <strong className="text-slate-200 font-mono">shell32.dll</strong>
            <p className="text-[11px] mt-1">Gère le System Tray (`Shell_NotifyIcon`) et les infobulles Windows.</p>
          </div>
          <div className="p-2.5 bg-slate-950/60 rounded-lg border border-slate-800/60">
            <strong className="text-slate-200 font-mono">gdi32.dll</strong>
            <p className="text-[11px] mt-1">Fournit le rendu graphique double-buffered sans scintillement pour le flyout.</p>
          </div>
          <div className="p-2.5 bg-slate-950/60 rounded-lg border border-slate-800/60">
            <strong className="text-slate-200 font-mono">user32.dll</strong>
            <p className="text-[11px] mt-1">Gère la boucle des messages Windows, les menus et les fenêtres popups.</p>
          </div>
        </div>
      </div>
    </div>
  );
};
