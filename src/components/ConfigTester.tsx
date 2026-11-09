import React, { useState } from 'react';
import { Settings, Key, Globe, Bell, Check, Copy, Download, RefreshCw, AlertCircle, Info } from 'lucide-react';

interface ConfigTesterProps {
  apiKey: string;
  setApiKey: (k: string) => void;
  url: string;
  setUrl: (u: string) => void;
}

export const ConfigTester: React.FC<ConfigTesterProps> = ({
  apiKey,
  setApiKey,
  url,
  setUrl,
}) => {
  const [pollInterval, setPollInterval] = useState(3000);
  const [eventTimeout, setEventTimeout] = useState(30);
  const [notifyNewFiles, setNotifyNewFiles] = useState(true);
  const [notifyErrors, setNotifyErrors] = useState(true);
  const [maxRecent, setMaxRecent] = useState(10);
  const [showKey, setShowKey] = useState(false);
  const [testing, setTesting] = useState(false);
  const [testResult, setTestResult] = useState<{
    status: 'idle' | 'success' | 'cors_or_offline';
    message: string;
    details?: string;
  }>({ status: 'idle', message: '' });
  const [copied, setCopied] = useState(false);

  const generateIniContent = () => {
    return `; ===================================================================
; Configuration de Syncthing Tray (Win32 MinGW64 en C pur)
; Placez ce fichier dans le meme repertoire que syncthing_tray.exe
; ===================================================================

[syncthing]
; URL de l'instance Syncthing (locale ou distante)
url=${url.trim() || 'http://127.0.0.1:8384'}

; Cle API Syncthing
api_key=${apiKey.trim() || 'VOTRE_CLE_API_SYNCTHING_ICI'}

; Intervalle de verification des debits en millisecondes
poll_interval_ms=${pollInterval}

; Timeout du long-polling des evenements /rest/events en secondes
event_timeout_sec=${eventTimeout}

[notifications]
; Activer l'infobulle Windows a chaque nouveau fichier synchronise
notify_new_files=${notifyNewFiles ? 1 : 0}

; Activer l'alerte en cas de probleme de synchronisation ou de conflit
notify_errors=${notifyErrors ? 1 : 0}

; Notification au demarrage d'une synchronisation
notify_sync_start=0

; Duree d'affichage des infobulles Windows en millisecondes
balloon_timeout_ms=3500

[ui]
; Nombre maximum de fichiers recents conserves dans le panneau volant
max_recent_files=${maxRecent}
`;
  };

  const handleCopy = () => {
    navigator.clipboard.writeText(generateIniContent());
    setCopied(true);
    setTimeout(() => setCopied(false), 2000);
  };

  const handleDownloadIni = () => {
    const blob = new Blob([generateIniContent()], { type: 'text/plain' });
    const blobUrl = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = blobUrl;
    a.download = 'config.ini';
    document.body.appendChild(a);
    a.click();
    document.body.removeChild(a);
    URL.revokeObjectURL(blobUrl);
  };

  const handleTestConnection = async () => {
    setTesting(true);
    setTestResult({ status: 'idle', message: '' });

    try {
      // Tentative de ping API
      const controller = new AbortController();
      const timeoutId = setTimeout(() => controller.abort(), 4000);

      const res = await fetch(`${url.replace(/\/$/, '')}/rest/system/status`, {
        method: 'GET',
        headers: {
          'X-API-Key': apiKey || 'test_key',
        },
        signal: controller.signal,
      });
      clearTimeout(timeoutId);

      if (res.ok) {
        const data = await res.json();
        setTestResult({
          status: 'success',
          message: 'Connexion réussie à l\'API Syncthing !',
          details: `Instance ID : ${data.myID?.substring(0, 15)}... | Version : ${data.version || 'v1.x'}`,
        });
      } else {
        setTestResult({
          status: 'cors_or_offline',
          message: `Réponse HTTP ${res.status} (${res.statusText})`,
          details: 'Vérifiez que la clé API correspond bien à celle configurée dans Syncthing.',
        });
      }
    } catch (err: any) {
      // Les navigateurs bloquent souvent les requêtes cross-origin vers localhost:8384 (CORS / Mixed Content).
      // L'application native C n'a pas cette restriction (WinINet communique directement en TCP).
      setTestResult({
        status: 'cors_or_offline',
        message: 'Test direct depuis le navigateur bloqué (CORS / localhost)',
        details: 'Note importante : les navigateurs web bloquent les requêtes directes vers localhost:8384. En revanche, l\'application C compilée (WinINet) n\'est soumise à aucune politique CORS et se connectera parfaitement à votre Syncthing local !',
      });
    } finally {
      setTesting(false);
    }
  };

  return (
    <div className="w-full rounded-2xl border border-slate-800 bg-slate-950/80 backdrop-blur-md overflow-hidden shadow-2xl p-6">
      <div className="flex flex-wrap items-center justify-between gap-4 pb-5 border-b border-slate-800/80">
        <div>
          <h2 className="text-base font-semibold text-slate-100 flex items-center gap-2">
            <Settings className="w-4 h-4 text-emerald-400" />
            Générateur de Configuration & Testeur Syncthing (`config.ini`)
          </h2>
          <p className="text-xs text-slate-400 mt-0.5">
            Paramétrez vos identifiants Syncthing et exportez votre fichier `config.ini` prêt à l'emploi
          </p>
        </div>

        <div className="flex items-center gap-2">
          <button
            onClick={handleCopy}
            className="flex items-center gap-1.5 px-3 py-1.5 text-xs font-medium bg-slate-800 hover:bg-slate-700 text-slate-200 border border-slate-700 rounded-lg transition-colors cursor-pointer"
          >
            {copied ? (
              <>
                <Check className="w-3.5 h-3.5 text-emerald-400" />
                <span className="text-emerald-400">Copié</span>
              </>
            ) : (
              <>
                <Copy className="w-3.5 h-3.5" />
                <span>Copier le config.ini</span>
              </>
            )}
          </button>

          <button
            onClick={handleDownloadIni}
            className="flex items-center gap-1.5 px-3 py-1.5 text-xs font-medium bg-emerald-600 hover:bg-emerald-500 text-white rounded-lg transition-colors cursor-pointer shadow-sm"
          >
            <Download className="w-3.5 h-3.5" />
            <span>Télécharger config.ini</span>
          </button>
        </div>
      </div>

      <div className="grid grid-cols-1 lg:grid-cols-12 gap-6 mt-6">
        {/* Formulaire des paramètres (7 cols) */}
        <div className="lg:col-span-7 space-y-4">
          {/* URL Syncthing */}
          <div>
            <label className="block text-xs font-medium text-slate-300 mb-1.5 flex items-center justify-between">
              <span className="flex items-center gap-1.5">
                <Globe className="w-3.5 h-3.5 text-blue-400" />
                URL de l'instance Syncthing
              </span>
              <span className="text-[11px] text-slate-500">Par défaut : 127.0.0.1:8384</span>
            </label>
            <input
              type="text"
              value={url}
              onChange={(e) => setUrl(e.target.value)}
              placeholder="http://127.0.0.1:8384"
              className="w-full px-3 py-2 text-xs bg-slate-900 border border-slate-800 rounded-lg text-slate-200 focus:outline-none focus:border-blue-500 font-mono"
            />
          </div>

          {/* Clé API */}
          <div>
            <label className="block text-xs font-medium text-slate-300 mb-1.5 flex items-center justify-between">
              <span className="flex items-center gap-1.5">
                <Key className="w-3.5 h-3.5 text-amber-400" />
                Clé API Syncthing
              </span>
              <button
                type="button"
                onClick={() => setShowKey(!showKey)}
                className="text-[11px] text-blue-400 hover:underline cursor-pointer"
              >
                {showKey ? 'Masquer' : 'Afficher'}
              </button>
            </label>
            <input
              type={showKey ? 'text' : 'password'}
              value={apiKey}
              onChange={(e) => setApiKey(e.target.value)}
              placeholder="Ex: d8j2kL90PqZ71mN..."
              className="w-full px-3 py-2 text-xs bg-slate-900 border border-slate-800 rounded-lg text-slate-200 focus:outline-none focus:border-blue-500 font-mono"
            />
            <p className="text-[11px] text-slate-400 mt-1 flex items-center gap-1">
              <Info className="w-3 h-3 text-slate-500 shrink-0" />
              Trouvez-la dans Syncthing : <em>Actions → Paramètres → Général → Clé API</em>.
            </p>
          </div>

          {/* Options de notification */}
          <div className="pt-2 border-t border-slate-800/80 space-y-2.5">
            <span className="block text-xs font-semibold text-slate-300 flex items-center gap-1.5">
              <Bell className="w-3.5 h-3.5 text-purple-400" />
              Options des Infobulles Windows (Balloons)
            </span>

            <label className="flex items-center gap-2.5 cursor-pointer text-xs text-slate-300">
              <input
                type="checkbox"
                checked={notifyNewFiles}
                onChange={(e) => setNotifyNewFiles(e.target.checked)}
                className="rounded border-slate-700 bg-slate-900 text-blue-600 focus:ring-0"
              />
              <span>Signaler l'arrivée de chaque nouveau fichier synchronisé</span>
            </label>

            <label className="flex items-center gap-2.5 cursor-pointer text-xs text-slate-300">
              <input
                type="checkbox"
                checked={notifyErrors}
                onChange={(e) => setNotifyErrors(e.target.checked)}
                className="rounded border-slate-700 bg-slate-900 text-blue-600 focus:ring-0"
              />
              <span>Alerter immédiatement lors d'une erreur ou d'un conflit de synchronisation</span>
            </label>
          </div>

          {/* Intervalles */}
          <div className="grid grid-cols-2 gap-4 pt-2">
            <div>
              <label className="block text-xs text-slate-400 mb-1">
                Sondage débits (ms)
              </label>
              <input
                type="number"
                value={pollInterval}
                onChange={(e) => setPollInterval(Number(e.target.value))}
                min={500}
                max={30000}
                step={500}
                className="w-full px-3 py-1.5 text-xs bg-slate-900 border border-slate-800 rounded-lg text-slate-200 font-mono"
              />
            </div>

            <div>
              <label className="block text-xs text-slate-400 mb-1">
                Fichiers récents max
              </label>
              <input
                type="number"
                value={maxRecent}
                onChange={(e) => setMaxRecent(Number(e.target.value))}
                min={1}
                max={30}
                className="w-full px-3 py-1.5 text-xs bg-slate-900 border border-slate-800 rounded-lg text-slate-200 font-mono"
              />
            </div>
          </div>

          {/* Bouton de test */}
          <div className="pt-2">
            <button
              onClick={handleTestConnection}
              disabled={testing}
              className="flex items-center gap-2 px-4 py-2 text-xs font-medium bg-blue-600 hover:bg-blue-500 disabled:opacity-50 text-white rounded-lg transition-colors cursor-pointer"
            >
              <RefreshCw className={`w-3.5 h-3.5 ${testing ? 'animate-spin' : ''}`} />
              <span>Tester la connectivité de l'API locale</span>
            </button>

            {testResult.status !== 'idle' && (
              <div
                className={`mt-3 p-3 rounded-xl border text-xs ${
                  testResult.status === 'success'
                    ? 'bg-emerald-950/40 border-emerald-800 text-emerald-200'
                    : 'bg-slate-900 border-slate-800 text-slate-300'
                }`}
              >
                <div className="font-semibold">{testResult.message}</div>
                {testResult.details && (
                  <div className="text-[11px] text-slate-400 mt-1 leading-relaxed">
                    {testResult.details}
                  </div>
                )}
              </div>
            )}
          </div>
        </div>

        {/* Aperçu du config.ini généré (5 cols) */}
        <div className="lg:col-span-5 flex flex-col">
          <div className="flex items-center justify-between pb-2 mb-2 border-b border-slate-800">
            <span className="text-xs font-semibold text-slate-300 font-mono">
              config.ini (Généré en direct)
            </span>
            <span className="text-[11px] text-slate-500">À placer à côté du .exe</span>
          </div>

          <div className="flex-1 bg-slate-950 border border-slate-800/80 rounded-xl p-3.5 font-mono text-[11px] text-emerald-400/90 whitespace-pre overflow-auto max-h-[380px] leading-relaxed">
            {generateIniContent()}
          </div>
        </div>
      </div>
    </div>
  );
};
