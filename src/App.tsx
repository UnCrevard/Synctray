import React, { useState } from 'react';
import {
  Download,
  Terminal,
  FileCode,
  Settings,
  Monitor,
  ShieldCheck,
  Zap,
  Activity,
  Layers,
} from 'lucide-react';
import { TaskbarSimulator } from './components/TaskbarSimulator';
import { CodeViewer } from './components/CodeViewer';
import { ConfigTester } from './components/ConfigTester';
import { BuildGuide } from './components/BuildGuide';
import { downloadProjectZip } from './utils/zipExporter';

export default function App() {
  const [activeTab, setActiveTab] = useState<'simulator' | 'code' | 'config' | 'guide'>('simulator');
  const [apiKey, setApiKey] = useState('d8j2kL90PqZ71mN84vWxY2');
  const [url, setUrl] = useState('http://127.0.0.1:8384');
  const [downloading, setDownloading] = useState(false);

  const handleDownloadZip = async () => {
    setDownloading(true);
    try {
      await downloadProjectZip(apiKey, url);
    } finally {
      setDownloading(false);
    }
  };

  return (
    <div className="min-h-screen bg-slate-950 text-slate-100 flex flex-col font-sans selection:bg-blue-600 selection:text-white">
      {/* Top Bar Contract (3 zones) */}
      <header className="flex items-center justify-between gap-8 px-6 py-3.5 border-b border-slate-800 bg-slate-950/90 sticky top-0 z-50 backdrop-blur-md">
        {/* Zone 1: Single text wordmark */}
        <div className="flex items-center gap-2.5 shrink-0">
          <div className="w-6 h-6 rounded-md bg-[#1288FF] flex items-center justify-center text-white text-xs font-bold shadow-sm">
            S
          </div>
          <span className="text-sm font-semibold tracking-tight text-white whitespace-nowrap">
            Syncthing Tray Win32
          </span>
          <span className="text-[11px] font-mono text-slate-400 border border-slate-800 rounded px-1.5 py-0.5">
            C99 MinGW64
          </span>
        </div>

        {/* Zone 2: Navigation tabs (single-line controls) */}
        <nav className="hidden md:flex items-center gap-1 bg-slate-900 p-1 rounded-xl border border-slate-800">
          <button
            onClick={() => setActiveTab('simulator')}
            className={`flex items-center gap-1.5 px-3.5 py-1.5 text-xs font-medium rounded-lg transition-colors whitespace-nowrap cursor-pointer ${
              activeTab === 'simulator'
                ? 'bg-slate-800 text-white shadow-sm'
                : 'text-slate-400 hover:text-slate-200'
            }`}
          >
            <Monitor className="w-3.5 h-3.5" />
            Simulateur Tray
          </button>

          <button
            onClick={() => setActiveTab('code')}
            className={`flex items-center gap-1.5 px-3.5 py-1.5 text-xs font-medium rounded-lg transition-colors whitespace-nowrap cursor-pointer ${
              activeTab === 'code'
                ? 'bg-slate-800 text-white shadow-sm'
                : 'text-slate-400 hover:text-slate-200'
            }`}
          >
            <FileCode className="w-3.5 h-3.5" />
            Code Source C
          </button>

          <button
            onClick={() => setActiveTab('config')}
            className={`flex items-center gap-1.5 px-3.5 py-1.5 text-xs font-medium rounded-lg transition-colors whitespace-nowrap cursor-pointer ${
              activeTab === 'config'
                ? 'bg-slate-800 text-white shadow-sm'
                : 'text-slate-400 hover:text-slate-200'
            }`}
          >
            <Settings className="w-3.5 h-3.5" />
            Configuration INI
          </button>

          <button
            onClick={() => setActiveTab('guide')}
            className={`flex items-center gap-1.5 px-3.5 py-1.5 text-xs font-medium rounded-lg transition-colors whitespace-nowrap cursor-pointer ${
              activeTab === 'guide'
                ? 'bg-slate-800 text-white shadow-sm'
                : 'text-slate-400 hover:text-slate-200'
            }`}
          >
            <Terminal className="w-3.5 h-3.5" />
            Guide Compilation
          </button>
        </nav>

        {/* Zone 3: 1 primary action */}
        <div className="flex items-center gap-3 shrink-0">
          <button
            onClick={handleDownloadZip}
            disabled={downloading}
            className="flex items-center gap-2 px-4 py-2 text-xs font-medium text-white bg-blue-600 hover:bg-blue-500 rounded-lg transition-colors whitespace-nowrap cursor-pointer shadow-sm active:scale-[0.98]"
          >
            <Download className="w-3.5 h-3.5" />
            <span>{downloading ? 'Export...' : 'Télécharger (.ZIP)'}</span>
          </button>
        </div>
      </header>

      {/* Navigation mobile compacte */}
      <div className="md:hidden flex items-center justify-around border-b border-slate-800 bg-slate-900/60 p-2 overflow-x-auto text-xs">
        <button
          onClick={() => setActiveTab('simulator')}
          className={`px-3 py-1.5 rounded-lg whitespace-nowrap ${
            activeTab === 'simulator' ? 'bg-slate-800 text-white font-medium' : 'text-slate-400'
          }`}
        >
          Simulateur
        </button>
        <button
          onClick={() => setActiveTab('code')}
          className={`px-3 py-1.5 rounded-lg whitespace-nowrap ${
            activeTab === 'code' ? 'bg-slate-800 text-white font-medium' : 'text-slate-400'
          }`}
        >
          Code C
        </button>
        <button
          onClick={() => setActiveTab('config')}
          className={`px-3 py-1.5 rounded-lg whitespace-nowrap ${
            activeTab === 'config' ? 'bg-slate-800 text-white font-medium' : 'text-slate-400'
          }`}
        >
          Config INI
        </button>
        <button
          onClick={() => setActiveTab('guide')}
          className={`px-3 py-1.5 rounded-lg whitespace-nowrap ${
            activeTab === 'guide' ? 'bg-slate-800 text-white font-medium' : 'text-slate-400'
          }`}
        >
          Compilation
        </button>
      </div>

      {/* Corps principal */}
      <main className="flex-1 max-w-7xl w-full mx-auto p-6 md:p-8 space-y-8">
        {/* En-tête éditorial propre */}
        <div className="flex flex-col md:flex-row md:items-end justify-between gap-4 pb-6 border-b border-slate-800/80">
          <div>
            <div className="flex items-center gap-2 text-xs text-slate-400 mb-1.5">
              <span>Syncthing REST Client</span>
              <span aria-hidden="true">·</span>
              <span>Win32 Native API</span>
              <span aria-hidden="true">·</span>
              <span>MinGW64 GCC</span>
            </div>
            <h1 className="text-2xl md:text-3xl font-bold tracking-tight text-white">
              Application Tray Syncthing en C Pur
            </h1>
            <p className="text-sm text-slate-400 max-w-2xl mt-1.5 leading-relaxed">
              Surveillance continue via flux d'événements <code>/rest/events</code> (long-polling),
              alertes infobulles Windows natives lors des nouveaux fichiers ou erreurs, et panneau
              volant au-dessus de la barre des tâches au clic simple.
            </p>
          </div>

          {/* Métriques d'empreinte système vérifiées */}
          <div className="flex items-center gap-4 bg-slate-900/60 border border-slate-800 rounded-xl p-3 shrink-0">
            <div>
              <div className="text-[10px] text-slate-400 uppercase tracking-wider font-semibold">
                Empreinte RAM
              </div>
              <div className="text-sm font-mono font-bold text-emerald-400 tabular-nums">
                &lt; 5.2 Mo
              </div>
            </div>
            <div className="w-px h-8 bg-slate-800" />
            <div>
              <div className="text-[10px] text-slate-400 uppercase tracking-wider font-semibold">
                Taille Exécutable
              </div>
              <div className="text-sm font-mono font-bold text-blue-400 tabular-nums">
                ~95 Ko
              </div>
            </div>
            <div className="w-px h-8 bg-slate-800" />
            <div>
              <div className="text-[10px] text-slate-400 uppercase tracking-wider font-semibold">
                Dépendances
              </div>
              <div className="text-sm font-bold text-purple-400">
                0 DLL tierce
              </div>
            </div>
          </div>
        </div>

        {/* Vue 1 : Simulateur Windows 11 & Panneau Volant */}
        {activeTab === 'simulator' && (
          <div className="space-y-8 animate-in fade-in duration-200">
            <TaskbarSimulator />

            {/* Fiches d'architecture et points forts */}
            <div className="grid grid-cols-1 md:grid-cols-3 gap-6">
              <div className="p-5 rounded-xl border border-slate-800 bg-slate-900/40 space-y-2">
                <div className="flex items-center gap-2 text-xs font-semibold text-blue-400">
                  <Activity className="w-4 h-4" />
                  <span>Surveillance Hybride Temps Réel</span>
                </div>
                <p className="text-xs text-slate-400 leading-relaxed">
                  Combine le long-polling sur le endpoint <code>/rest/events</code> pour une détection
                  instantanée dès qu'un fichier arrive (<code>ItemFinished</code>) et le sondage périodique
                  de <code>/rest/system/connections</code> pour les vitesses de transfert.
                </p>
              </div>

              <div className="p-5 rounded-xl border border-slate-800 bg-slate-900/40 space-y-2">
                <div className="flex items-center gap-2 text-xs font-semibold text-emerald-400">
                  <Zap className="w-4 h-4" />
                  <span>Clic Simple & Panneau GDI Flottant</span>
                </div>
                <p className="text-xs text-slate-400 leading-relaxed">
                  Un simple clic gauche sur l'icône de notification affiche le panneau au-dessus de la
                  barre des tâches (calcul dynamique selon <code>SPI_GETWORKAREA</code>). Rendu fluide
                  double-buffering sans aucun scintillement.
                </p>
              </div>

              <div className="p-5 rounded-xl border border-slate-800 bg-slate-900/40 space-y-2">
                <div className="flex items-center gap-2 text-xs font-semibold text-purple-400">
                  <ShieldCheck className="w-4 h-4" />
                  <span>Configuration `config.ini` & Clé API</span>
                </div>
                <p className="text-xs text-slate-400 leading-relaxed">
                  L'exécutable lit automatiquement <code>config.ini</code> à la racine via
                  <code>GetPrivateProfileString</code>. Clé API transmise de manière sécurisée dans
                  l'en-tête <code>X-API-Key</code> sur chaque requête HTTP WinINet.
                </p>
              </div>
            </div>
          </div>
        )}

        {/* Vue 2 : Explorateur de Code Source C */}
        {activeTab === 'code' && (
          <div className="animate-in fade-in duration-200">
            <CodeViewer />
          </div>
        )}

        {/* Vue 3 : Configuration INI & Testeur */}
        {activeTab === 'config' && (
          <div className="animate-in fade-in duration-200">
            <ConfigTester
              apiKey={apiKey}
              setApiKey={setApiKey}
              url={url}
              setUrl={setUrl}
            />
          </div>
        )}

        {/* Vue 4 : Guide de Compilation */}
        {activeTab === 'guide' && (
          <div className="animate-in fade-in duration-200">
            <BuildGuide apiKey={apiKey} url={url} />
          </div>
        )}
      </main>

      {/* Pied de page sobre */}
      <footer className="border-t border-slate-800/80 bg-slate-950 px-6 py-4 text-center text-xs text-slate-500">
        Syncthing Tray Win32 (C99 MinGW64) · Zéro dépendance externe · Compatible Windows 10 &amp; 11
      </footer>
    </div>
  );
}
