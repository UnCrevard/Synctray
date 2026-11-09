import React, { useState, useEffect, useRef } from 'react';
import {
  Check,
  RefreshCw,
  AlertTriangle,
  Pause,
  Play,
  ExternalLink,
  ArrowDown,
  ArrowUp,
  Folder,
  FileCheck,
  FileX,
  Volume2,
  Wifi,
  ChevronUp,
  X,
  Sparkles,
} from 'lucide-react';

export type TrayState = 'idle' | 'syncing' | 'error' | 'paused';

export interface SyncedItem {
  id: string;
  name: string;
  folder: string;
  action: 'update' | 'delete' | 'create';
  isError: boolean;
  errorMsg?: string;
  timestamp: string;
}

export interface FolderStatus {
  id: string;
  label: string;
  progress: number;
  status: 'idle' | 'syncing' | 'error';
}

interface BalloonAlert {
  id: string;
  title: string;
  message: string;
  type: 'info' | 'error' | 'warning';
  time: string;
}

export const TaskbarSimulator: React.FC = () => {
  const [trayState, setTrayState] = useState<TrayState>('idle');
  const [isFlyoutOpen, setIsFlyoutOpen] = useState(false);
  const [isContextMenuOpen, setIsContextMenuOpen] = useState(false);
  const [downloadRate, setDownloadRate] = useState(0); // B/s
  const [uploadRate, setUploadRate] = useState(0);
  const [recentFiles, setRecentFiles] = useState<SyncedItem[]>([
    {
      id: '1',
      name: 'notes_reunion.docx',
      folder: 'Documents',
      action: 'update',
      isError: false,
      timestamp: '14:28:10',
    },
    {
      id: '2',
      name: 'archive_sauvegarde.tar.gz',
      folder: 'Sauvegardes',
      action: 'create',
      isError: false,
      timestamp: '14:25:44',
    },
    {
      id: '3',
      name: 'photo_famille_2026.jpg',
      folder: 'Photos',
      action: 'update',
      isError: false,
      timestamp: '14:22:01',
    },
  ]);

  const [folders, setFolders] = useState<FolderStatus[]>([
    { id: 'docs', label: 'Documents', progress: 100, status: 'idle' },
    { id: 'photos', label: 'Photos', progress: 100, status: 'idle' },
    { id: 'backup', label: 'Sauvegardes', progress: 100, status: 'idle' },
  ]);

  const [balloons, setBalloons] = useState<BalloonAlert[]>([]);
  const [currentTime, setCurrentTime] = useState('');
  const [currentDate, setCurrentDate] = useState('');
  const flyoutRef = useRef<HTMLDivElement>(null);
  const trayIconRef = useRef<HTMLButtonElement>(null);

  // Horloge Windows
  useEffect(() => {
    const updateClock = () => {
      const now = new Date();
      setCurrentTime(
        now.toLocaleTimeString('fr-FR', { hour: '2-digit', minute: '2-digit' })
      );
      setCurrentDate(
        now.toLocaleDateString('fr-FR', {
          day: '2-digit',
          month: '2-digit',
          year: 'numeric',
        })
      );
    };
    updateClock();
    const timer = setInterval(updateClock, 1000);
    return () => clearInterval(timer);
  }, []);

  // Débits simulés quand 'syncing'
  useEffect(() => {
    if (trayState === 'syncing') {
      const interval = setInterval(() => {
        setDownloadRate(Math.floor(800_000 + Math.random() * 950_000)); // ~1.2 Mo/s
        setUploadRate(Math.floor(150_000 + Math.random() * 250_000)); // ~250 Ko/s
      }, 1500);
      return () => clearInterval(interval);
    } else {
      setDownloadRate(0);
      setUploadRate(0);
    }
  }, [trayState]);

  // Fermer le flyout lors d'un clic extérieur (comme WM_ACTIVATE / WA_INACTIVE sous Windows)
  useEffect(() => {
    const handleClickOutside = (e: MouseEvent) => {
      if (
        flyoutRef.current &&
        !flyoutRef.current.contains(e.target as Node) &&
        trayIconRef.current &&
        !trayIconRef.current.contains(e.target as Node)
      ) {
        setIsFlyoutOpen(false);
        setIsContextMenuOpen(false);
      }
    };
    document.addEventListener('mousedown', handleClickOutside);
    return () => document.removeEventListener('mousedown', handleClickOutside);
  }, []);

  // Déclencher une infobulle Windows native simulée
  const triggerBalloon = (
    title: string,
    message: string,
    type: 'info' | 'error' | 'warning'
  ) => {
    const id = Date.now().toString();
    const newAlert: BalloonAlert = {
      id,
      title,
      message,
      type,
      time: new Date().toLocaleTimeString('fr-FR', {
        hour: '2-digit',
        minute: '2-digit',
        second: '2-digit',
      }),
    };
    setBalloons((prev) => [newAlert, ...prev.slice(0, 2)]);

    // Disparaît automatiquement après 4 secondes
    setTimeout(() => {
      setBalloons((prev) => prev.filter((b) => b.id !== id));
    }, 4500);
  };

  // Simuler arrivée d'un nouveau fichier (comme l'événement /rest/events ItemFinished)
  const simulateNewFile = () => {
    const sampleFiles = [
      { name: 'rapport_financier_q4.pdf', folder: 'Documents' },
      { name: 'IMG_4892_nature.raw', folder: 'Photos' },
      { name: 'database_dump_2026.sql', folder: 'Sauvegardes' },
      { name: 'contrat_signe_final.docx', folder: 'Documents' },
      { name: 'syncthing_tray_icon.png', folder: 'Projets' },
    ];
    const item = sampleFiles[Math.floor(Math.random() * sampleFiles.length)];
    const timeStr = new Date().toLocaleTimeString('fr-FR', {
      hour: '2-digit',
      minute: '2-digit',
      second: '2-digit',
    });

    const newSynced: SyncedItem = {
      id: Date.now().toString(),
      name: item.name,
      folder: item.folder,
      action: 'create',
      isError: false,
      timestamp: timeStr,
    };

    setRecentFiles((prev) => [newSynced, ...prev.slice(0, 9)]);
    setTrayState('syncing');

    // Infobulle Windows Tray
    triggerBalloon(
      'Syncthing — Nouveau fichier synchronisé',
      `${item.name}\nDossier : ${item.folder}`,
      'info'
    );

    // Repasser en idle après courte synchro
    setTimeout(() => {
      setTrayState('idle');
    }, 2800);
  };

  // Simuler une erreur de synchronisation (StateChanged = error ou ItemFinished avec error)
  const simulateSyncError = () => {
    const timeStr = new Date().toLocaleTimeString('fr-FR', {
      hour: '2-digit',
      minute: '2-digit',
      second: '2-digit',
    });
    const errorItem: SyncedItem = {
      id: Date.now().toString(),
      name: 'fichier_verrouille.xlsx',
      folder: 'Documents',
      action: 'update',
      isError: true,
      errorMsg: 'Accès refusé : fichier ouvert dans une autre application',
      timestamp: timeStr,
    };
    setRecentFiles((prev) => [errorItem, ...prev.slice(0, 9)]);
    setTrayState('error');

    triggerBalloon(
      'Syncthing — Problème de synchronisation',
      'Conflit ou fichier verrouillé : fichier_verrouille.xlsx\n(Dossier : Documents)',
      'error'
    );
  };

  const togglePause = () => {
    if (trayState === 'paused') {
      setTrayState('idle');
      triggerBalloon('Syncthing', 'Synchronisation reprise.', 'info');
    } else {
      setTrayState('paused');
      triggerBalloon('Syncthing', 'Synchronisation mise en pause.', 'warning');
    }
  };

  const formatSpeed = (bps: number) => {
    if (bps >= 1024 * 1024) return `${(bps / (1024 * 1024)).toFixed(1)} Mo/s`;
    if (bps >= 1024) return `${(bps / 1024).toFixed(1)} Ko/s`;
    return `${bps} o/s`;
  };

  // Helper icône tray
  const renderTrayIconSymbol = () => {
    switch (trayState) {
      case 'syncing':
        return (
          <span className="relative flex items-center justify-center w-5 h-5 bg-amber-500 rounded-full shadow-sm text-slate-950 font-bold">
            <RefreshCw className="w-3 h-3 text-white animate-spin" />
          </span>
        );
      case 'error':
        return (
          <span className="relative flex items-center justify-center w-5 h-5 bg-rose-500 rounded-full shadow-sm text-white font-bold">
            <AlertTriangle className="w-3 h-3 text-white" />
          </span>
        );
      case 'paused':
        return (
          <span className="relative flex items-center justify-center w-5 h-5 bg-slate-500 rounded-full shadow-sm text-white">
            <Pause className="w-3 h-3 text-white" />
          </span>
        );
      case 'idle':
      default:
        return (
          <span className="relative flex items-center justify-center w-5 h-5 bg-[#1288FF] border border-cyan-400/50 rounded-full shadow-sm text-white">
            <Check className="w-3 h-3 text-white stroke-[3]" />
          </span>
        );
    }
  };

  return (
    <div className="relative w-full rounded-2xl border border-slate-800 bg-slate-950/80 backdrop-blur-md overflow-hidden shadow-2xl flex flex-col">
      {/* Barre de contrôle supérieure de simulation */}
      <div className="flex flex-wrap items-center justify-between gap-3 px-5 py-3.5 border-b border-slate-800/80 bg-slate-900/60">
        <div className="flex items-center gap-2">
          <span className="w-2.5 h-2.5 rounded-full bg-emerald-500 animate-pulse" />
          <span className="text-xs font-semibold uppercase tracking-wider text-slate-300">
            Simulateur Windows 11 en Direct
          </span>
          <span className="text-xs text-slate-500">·</span>
          <span className="text-xs text-slate-400">
            Comportement identique au code C MinGW64
          </span>
        </div>

        {/* Boutons d'injection d'événements Syncthing */}
        <div className="flex flex-wrap items-center gap-2">
          <button
            onClick={simulateNewFile}
            className="flex items-center gap-1.5 px-3 py-1.5 text-xs font-medium bg-emerald-500/10 hover:bg-emerald-500/20 text-emerald-400 border border-emerald-500/30 rounded-lg transition-colors cursor-pointer"
            title="Simule l'arrivée d'un nouveau fichier via l'API /rest/events"
          >
            <Sparkles className="w-3.5 h-3.5" />
            + Arrivée d'un fichier
          </button>

          <button
            onClick={simulateSyncError}
            className="flex items-center gap-1.5 px-3 py-1.5 text-xs font-medium bg-rose-500/10 hover:bg-rose-500/20 text-rose-400 border border-rose-500/30 rounded-lg transition-colors cursor-pointer"
            title="Simule une alerte d'erreur de synchronisation"
          >
            <AlertTriangle className="w-3.5 h-3.5" />
            + Simuler Erreur
          </button>

          <button
            onClick={() =>
              setTrayState((s) => (s === 'syncing' ? 'idle' : 'syncing'))
            }
            className="flex items-center gap-1.5 px-3 py-1.5 text-xs font-medium bg-slate-800 hover:bg-slate-700 text-slate-200 border border-slate-700 rounded-lg transition-colors cursor-pointer"
          >
            <RefreshCw
              className={`w-3.5 h-3.5 ${trayState === 'syncing' ? 'animate-spin text-amber-400' : ''}`}
            />
            {trayState === 'syncing' ? 'Arrêter synchro' : 'Activer synchro'}
          </button>

          <button
            onClick={togglePause}
            className="flex items-center gap-1.5 px-3 py-1.5 text-xs font-medium bg-slate-800 hover:bg-slate-700 text-slate-200 border border-slate-700 rounded-lg transition-colors cursor-pointer"
          >
            {trayState === 'paused' ? (
              <Play className="w-3.5 h-3.5 text-emerald-400" />
            ) : (
              <Pause className="w-3.5 h-3.5 text-slate-400" />
            )}
            {trayState === 'paused' ? 'Reprendre' : 'Pause'}
          </button>
        </div>
      </div>

      {/* Surface du Bureau Windows virtuel avec fond d'écran sombre */}
      <div className="relative min-h-[460px] w-full bg-gradient-to-b from-slate-900 via-slate-950 to-slate-950 p-6 flex flex-col justify-end items-end overflow-hidden">
        {/* Légère illumination d'arrière-plan */}
        <div className="absolute inset-0 bg-[radial-gradient(circle_at_top,_var(--tw-gradient-stops))] from-blue-900/10 via-transparent to-transparent pointer-events-none" />

        {/* Message informatif d'aide */}
        <div className="absolute top-6 left-6 max-w-sm pointer-events-none">
          <div className="bg-slate-900/70 border border-slate-800/80 rounded-xl p-3.5 backdrop-blur-sm">
            <h4 className="text-xs font-semibold text-slate-200">
              Interaction avec l'icône dans la zone de notification :
            </h4>
            <p className="text-[11px] text-slate-400 mt-1 leading-relaxed">
              • <strong className="text-slate-300">Clic gauche simple</strong> :
              affiche / masque le panneau volant au-dessus de la barre des
              tâches.
              <br />• <strong className="text-slate-300">Clic droit</strong> :
              ouvre le menu contextuel natif Win32.
              <br />• Cliquez sur les boutons du panneau volant pour tester les
              actions directes (pause, Web UI).
            </p>
          </div>
        </div>

        {/* Infobulles Windows Natives simulées (Balloons) */}
        <div className="absolute bottom-16 right-6 flex flex-col gap-2.5 z-40 max-w-sm">
          {balloons.map((b) => (
            <div
              key={b.id}
              className={`p-3.5 rounded-xl border shadow-xl backdrop-blur-md transition-all animate-in slide-in-from-right-4 duration-200 ${
                b.type === 'error'
                  ? 'bg-rose-950/90 border-rose-800 text-rose-100'
                  : b.type === 'warning'
                    ? 'bg-amber-950/90 border-amber-800 text-amber-100'
                    : 'bg-slate-900/95 border-slate-700 text-slate-100'
              }`}
            >
              <div className="flex items-start justify-between gap-3">
                <div className="flex items-center gap-2">
                  {b.type === 'error' ? (
                    <AlertTriangle className="w-4 h-4 text-rose-400 shrink-0" />
                  ) : b.type === 'warning' ? (
                    <Pause className="w-4 h-4 text-amber-400 shrink-0" />
                  ) : (
                    <FileCheck className="w-4 h-4 text-emerald-400 shrink-0" />
                  )}
                  <span className="text-xs font-semibold">{b.title}</span>
                </div>
                <button
                  onClick={() =>
                    setBalloons((prev) => prev.filter((item) => item.id !== b.id))
                  }
                  className="text-slate-400 hover:text-white cursor-pointer"
                >
                  <X className="w-3.5 h-3.5" />
                </button>
              </div>
              <p className="text-xs text-slate-300 mt-1.5 whitespace-pre-line leading-relaxed">
                {b.message}
              </p>
              <div className="mt-1 text-[10px] text-slate-400 text-right">
                {b.time}
              </div>
            </div>
          ))}
        </div>

        {/* PANNEAU VOLANT WIN32 (GDI Flyout Window Simulation) */}
        {isFlyoutOpen && (
          <div
            ref={flyoutRef}
            className="absolute bottom-16 right-6 w-[380px] bg-[#18181b] border border-[#323238] rounded-xl shadow-2xl p-4 z-50 text-slate-100 animate-in fade-in zoom-in-95 duration-150"
            style={{
              boxShadow: '0 20px 40px -10px rgba(0,0,0,0.8), 0 0 1px rgba(255,255,255,0.1)',
            }}
          >
            {/* 1. En-tête */}
            <div className="flex items-center justify-between pb-3 border-b border-[#2d2d34]">
              <div className="flex items-center gap-2">
                <div className="w-5 h-5 rounded-full bg-[#1288FF] flex items-center justify-center text-white text-[10px] font-bold">
                  S
                </div>
                <h3 className="font-semibold text-sm text-[#f4f4f5]">
                  Syncthing
                </h3>
              </div>

              {/* Statut avec pastille */}
              <div className="flex items-center gap-1.5">
                <span
                  className={`w-2 h-2 rounded-full ${
                    trayState === 'syncing'
                      ? 'bg-amber-400 animate-pulse'
                      : trayState === 'error'
                        ? 'bg-rose-500'
                        : trayState === 'paused'
                          ? 'bg-slate-400'
                          : 'bg-emerald-500'
                  }`}
                />
                <span
                  className={`text-xs font-medium ${
                    trayState === 'syncing'
                      ? 'text-amber-400'
                      : trayState === 'error'
                        ? 'text-rose-400'
                        : trayState === 'paused'
                          ? 'text-slate-400'
                          : 'text-emerald-400'
                  }`}
                >
                  {trayState === 'syncing'
                    ? 'Synchronisation en cours'
                    : trayState === 'error'
                      ? 'Erreur de synchro'
                      : trayState === 'paused'
                        ? 'En pause'
                        : 'Synchronisé'}
                </span>
              </div>
            </div>

            {/* 2. Vitesses de transfert */}
            <div className="grid grid-cols-2 gap-3 mt-3 p-3 bg-[#202024] border border-[#2d2d34] rounded-lg">
              <div>
                <div className="flex items-center gap-1 text-[11px] text-[#a1a1aa]">
                  <ArrowDown className="w-3 h-3 text-emerald-400" />
                  <span>Réception</span>
                </div>
                <div className="text-sm font-mono font-medium text-emerald-400 mt-0.5 tabular-nums">
                  {formatSpeed(downloadRate)}
                </div>
              </div>

              <div>
                <div className="flex items-center gap-1 text-[11px] text-[#a1a1aa]">
                  <ArrowUp className="w-3 h-3 text-[#1288ff]" />
                  <span>Envoi</span>
                </div>
                <div className="text-sm font-mono font-medium text-[#1288ff] mt-0.5 tabular-nums">
                  {formatSpeed(uploadRate)}
                </div>
              </div>
            </div>

            {/* Boutons d'action rapides */}
            <div className="grid grid-cols-2 gap-2 mt-2.5">
              <button
                onClick={togglePause}
                className="flex items-center justify-center gap-1.5 py-1.5 px-3 bg-[#2d2d34] hover:bg-[#3c3c46] active:scale-[0.98] text-[#f4f4f5] text-xs font-medium rounded-md transition-all cursor-pointer"
              >
                {trayState === 'paused' ? (
                  <>
                    <Play className="w-3.5 h-3.5 text-emerald-400" />
                    Reprendre synchro
                  </>
                ) : (
                  <>
                    <Pause className="w-3.5 h-3.5 text-slate-300" />
                    Mettre en pause
                  </>
                )}
              </button>

              <a
                href="http://127.0.0.1:8384"
                target="_blank"
                rel="noreferrer"
                className="flex items-center justify-center gap-1.5 py-1.5 px-3 bg-[#2d2d34] hover:bg-[#3c3c46] active:scale-[0.98] text-[#f4f4f5] text-xs font-medium rounded-md transition-all"
              >
                <ExternalLink className="w-3.5 h-3.5 text-slate-300" />
                Ouvrir Web UI
              </a>
            </div>

            {/* 3. Dossiers Partagés */}
            <div className="mt-3.5">
              <div className="flex items-center justify-between text-xs font-semibold text-[#f4f4f5] mb-2">
                <span>Dossiers surveillés ({folders.length})</span>
                <span className="text-[11px] font-normal text-[#a1a1aa]">
                  Tous connectés
                </span>
              </div>

              <div className="space-y-1.5">
                {folders.map((f) => (
                  <div
                    key={f.id}
                    className="flex items-center justify-between p-2 bg-[#202024] border border-[#2d2d34] rounded-md text-xs"
                  >
                    <div className="flex items-center gap-2">
                      <Folder className="w-3.5 h-3.5 text-blue-400 shrink-0" />
                      <span className="font-medium text-[#f4f4f5]">
                        {f.label}
                      </span>
                    </div>

                    <div className="flex items-center gap-2">
                      {/* Mini barre de progression GDI */}
                      <div className="w-16 h-1.5 bg-[#323238] rounded-full overflow-hidden">
                        <div
                          className={`h-full ${
                            trayState === 'syncing'
                              ? 'bg-amber-400 w-3/4 animate-pulse'
                              : 'bg-emerald-500 w-full'
                          }`}
                        />
                      </div>
                      <span className="text-[10px] font-mono text-[#a1a1aa] w-7 text-right tabular-nums">
                        {trayState === 'syncing' ? '78%' : '100%'}
                      </span>
                    </div>
                  </div>
                ))}
              </div>
            </div>

            {/* 4. Derniers Fichiers Synchronisés & Alertes */}
            <div className="mt-3.5">
              <div className="flex items-center justify-between text-xs font-semibold text-[#f4f4f5] mb-2">
                <span>Fichiers récents & Alertes</span>
                <span className="text-[10px] font-normal text-[#a1a1aa]">
                  Flux /rest/events
                </span>
              </div>

              <div className="space-y-1.5 max-h-48 overflow-y-auto pr-1">
                {recentFiles.map((f) => (
                  <div
                    key={f.id}
                    className="flex items-start gap-2.5 p-2 bg-[#202024] border border-[#2d2d34] rounded-md text-xs"
                  >
                    <div className="mt-0.5 shrink-0">
                      {f.isError ? (
                        <div className="w-4 h-4 rounded-full bg-rose-500/20 border border-rose-500/40 flex items-center justify-center text-rose-400">
                          <FileX className="w-2.5 h-2.5" />
                        </div>
                      ) : (
                        <div className="w-4 h-4 rounded-full bg-emerald-500/20 border border-emerald-500/40 flex items-center justify-center text-emerald-400">
                          <Check className="w-2.5 h-2.5" />
                        </div>
                      )}
                    </div>

                    <div className="min-w-0 flex-1">
                      <div className="font-medium text-[#f4f4f5] truncate">
                        {f.name}
                      </div>
                      <div className="flex items-center gap-1.5 text-[10px] text-[#a1a1aa] mt-0.5">
                        <span>{f.folder}</span>
                        <span>·</span>
                        <span className="font-mono tabular-nums">
                          {f.timestamp}
                        </span>
                        {f.isError && (
                          <>
                            <span>·</span>
                            <span className="text-rose-400 font-medium">
                              Erreur
                            </span>
                          </>
                        )}
                      </div>
                      {f.errorMsg && (
                        <div className="text-[10px] text-rose-400/90 mt-1 bg-rose-950/30 p-1 rounded border border-rose-900/30">
                          {f.errorMsg}
                        </div>
                      )}
                    </div>
                  </div>
                ))}
              </div>
            </div>
          </div>
        )}

        {/* Menu Contextuel Clic Droit Win32 */}
        {isContextMenuOpen && (
          <div className="absolute bottom-14 right-20 w-56 bg-slate-900/95 border border-slate-700/80 rounded-lg shadow-2xl p-1 z-50 text-xs backdrop-blur-md">
            <button
              onClick={() => {
                window.open('http://127.0.0.1:8384', '_blank');
                setIsContextMenuOpen(false);
              }}
              className="w-full text-left px-3 py-1.5 rounded hover:bg-slate-800 text-slate-200 flex items-center justify-between cursor-pointer"
            >
              <span>Ouvrir Syncthing Web UI</span>
              <ExternalLink className="w-3.5 h-3.5 text-slate-400" />
            </button>
            <div className="my-1 border-t border-slate-800" />
            <button
              onClick={() => {
                togglePause();
                setIsContextMenuOpen(false);
              }}
              className="w-full text-left px-3 py-1.5 rounded hover:bg-slate-800 text-slate-200 cursor-pointer"
            >
              {trayState === 'paused'
                ? 'Reprendre la synchronisation'
                : 'Suspendre la synchronisation'}
            </button>
            <button
              onClick={() => {
                triggerBalloon(
                  'Syncthing Tray',
                  'Configuration config.ini rechargée avec succès.',
                  'info'
                );
                setIsContextMenuOpen(false);
              }}
              className="w-full text-left px-3 py-1.5 rounded hover:bg-slate-800 text-slate-200 cursor-pointer"
            >
              Recharger la configuration (config.ini)
            </button>
            <div className="my-1 border-t border-slate-800" />
            <button
              onClick={() => {
                alert(
                  'Syncthing Tray (Win32 MinGW64 en C pur)\nApplication sans dépendance externe développée en WinINet, GDI et Shell32.'
                );
                setIsContextMenuOpen(false);
              }}
              className="w-full text-left px-3 py-1.5 rounded hover:bg-slate-800 text-slate-200 cursor-pointer"
            >
              À propos de Syncthing Tray
            </button>
            <button
              onClick={() => {
                setIsContextMenuOpen(false);
                setIsFlyoutOpen(false);
              }}
              className="w-full text-left px-3 py-1.5 rounded hover:bg-rose-950/50 text-rose-300 cursor-pointer"
            >
              Quitter
            </button>
          </div>
        )}
      </div>

      {/* BARRE DES TÂCHES WINDOWS 11 (Taskbar) */}
      <div className="w-full h-12 bg-slate-900/95 border-t border-slate-800/80 px-4 flex items-center justify-between select-none z-30">
        {/* Zone centrale : Logo Windows et raccourcis factices */}
        <div className="flex items-center gap-1.5">
          <div
            className="w-8 h-8 rounded-md flex items-center justify-center hover:bg-slate-800/80 transition-colors cursor-pointer"
            title="Démarrer"
          >
            <svg
              className="w-4 h-4 text-blue-400"
              viewBox="0 0 16 16"
              fill="currentColor"
            >
              <rect x="1" y="1" width="6.5" height="6.5" />
              <rect x="8.5" y="1" width="6.5" height="6.5" />
              <rect x="1" y="8.5" width="6.5" height="6.5" />
              <rect x="8.5" y="8.5" width="6.5" height="6.5" />
            </svg>
          </div>
          <div className="w-8 h-8 rounded-md flex items-center justify-center hover:bg-slate-800/80 transition-colors text-slate-400 hover:text-white cursor-pointer">
            <Folder className="w-4 h-4 text-amber-400" />
          </div>
        </div>

        {/* Zone de notification (System Tray) */}
        <div className="flex items-center gap-1">
          {/* Chevron masqué */}
          <div className="w-6 h-8 flex items-center justify-center text-slate-400 hover:bg-slate-800/60 rounded cursor-pointer">
            <ChevronUp className="w-3.5 h-3.5" />
          </div>

          {/* ICÔNE TRAY SYNCTHING (INTERACTIVE EN 1 CLIC) */}
          <button
            ref={trayIconRef}
            onClick={() => setIsFlyoutOpen((prev) => !prev)}
            onContextMenu={(e) => {
              e.preventDefault();
              setIsContextMenuOpen((prev) => !prev);
            }}
            className={`relative px-2 h-8 rounded flex items-center justify-center transition-colors cursor-pointer ${
              isFlyoutOpen
                ? 'bg-slate-800 border border-slate-700'
                : 'hover:bg-slate-800/80'
            }`}
            title={
              trayState === 'syncing'
                ? `Syncthing - Synchronisation\nDown: ${formatSpeed(downloadRate)} | Up: ${formatSpeed(uploadRate)}`
                : trayState === 'error'
                  ? 'Syncthing - Erreur de synchronisation'
                  : trayState === 'paused'
                    ? 'Syncthing - En pause'
                    : 'Syncthing Tray - Synchronisé à jour'
            }
          >
            {renderTrayIconSymbol()}

            {/* Badge d'erreur ou d'activité */}
            {trayState === 'error' && (
              <span className="absolute -top-0.5 -right-0.5 w-2 h-2 rounded-full bg-rose-500 animate-ping" />
            )}
          </button>

          {/* Icônes système standard Windows */}
          <div className="flex items-center gap-1.5 px-2 py-1 rounded hover:bg-slate-800/60 text-slate-300 cursor-pointer">
            <Wifi className="w-3.5 h-3.5" />
            <Volume2 className="w-3.5 h-3.5" />
          </div>

          {/* Horloge et date */}
          <div
            className="flex flex-col items-end px-2 py-0.5 rounded hover:bg-slate-800/60 text-right cursor-pointer"
            title={currentDate}
          >
            <span className="text-xs font-mono font-medium text-slate-200 tabular-nums">
              {currentTime || '14:30'}
            </span>
            <span className="text-[10px] font-mono text-slate-400 tabular-nums">
              {currentDate || '09/11/2026'}
            </span>
          </div>
        </div>
      </div>
    </div>
  );
};
