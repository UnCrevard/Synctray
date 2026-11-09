import React, { useState } from 'react';
import { C_SOURCE_FILES, SourceFile } from '../data/cSourceFiles';
import { Copy, Check, FileCode, Terminal, Layers, Cpu, ShieldCheck } from 'lucide-react';

export const CodeViewer: React.FC = () => {
  const [selectedFile, setSelectedFile] = useState<SourceFile>(C_SOURCE_FILES[0]);
  const [copied, setCopied] = useState(false);
  const [categoryFilter, setCategoryFilter] = useState<string>('all');

  const filteredFiles =
    categoryFilter === 'all'
      ? C_SOURCE_FILES
      : C_SOURCE_FILES.filter((f) => f.category === categoryFilter);

  const handleCopy = () => {
    navigator.clipboard.writeText(selectedFile.content);
    setCopied(true);
    setTimeout(() => setCopied(false), 2000);
  };

  return (
    <div className="w-full rounded-2xl border border-slate-800 bg-slate-950/80 backdrop-blur-md overflow-hidden shadow-2xl flex flex-col">
      {/* En-tête avec filtres de catégorie */}
      <div className="flex flex-wrap items-center justify-between gap-3 px-6 py-4 border-b border-slate-800/80 bg-slate-900/60">
        <div>
          <h2 className="text-base font-semibold text-slate-100 flex items-center gap-2">
            <FileCode className="w-4 h-4 text-blue-400" />
            Explorateur de Code Source C (Win32 MinGW64)
          </h2>
          <p className="text-xs text-slate-400 mt-0.5">
            Code source C99 pur, zéro DLL tierce, compilable immédiatement avec gcc
          </p>
        </div>

        {/* Filtres de catégorie sans pill badge */}
        <div className="flex items-center gap-1 p-1 bg-slate-900 border border-slate-800 rounded-lg">
          {[
            { id: 'all', label: 'Tous les fichiers' },
            { id: 'core', label: 'Cœur & WinMain' },
            { id: 'api', label: 'API WinINet' },
            { id: 'ui', label: 'GDI & Tray' },
            { id: 'config', label: 'Configuration INI' },
            { id: 'build', label: 'Build & Makefile' },
          ].map((cat) => (
            <button
              key={cat.id}
              onClick={() => setCategoryFilter(cat.id)}
              className={`px-3 py-1 text-xs font-medium rounded-md transition-colors cursor-pointer whitespace-nowrap ${
                categoryFilter === cat.id
                  ? 'bg-slate-800 text-white shadow-sm'
                  : 'text-slate-400 hover:text-slate-200'
              }`}
            >
              {cat.label}
            </button>
          ))}
        </div>
      </div>

      {/* Conteneur principal avec volet gauche (fichiers) et volet droit (code) */}
      <div className="grid grid-cols-1 md:grid-cols-12 min-h-[580px]">
        {/* Liste des fichiers (3 colonnes) */}
        <div className="md:col-span-3 border-r border-slate-800/80 bg-slate-950/40 p-3 space-y-1 overflow-y-auto max-h-[640px]">
          {filteredFiles.map((file) => {
            const isSelected = selectedFile.name === file.name;
            return (
              <button
                key={file.name}
                onClick={() => setSelectedFile(file)}
                className={`w-full text-left px-3 py-2.5 rounded-lg text-xs transition-all flex items-start gap-2.5 cursor-pointer ${
                  isSelected
                    ? 'bg-blue-600/15 border border-blue-500/30 text-white font-medium'
                    : 'text-slate-400 hover:text-slate-200 hover:bg-slate-900/60 border border-transparent'
                }`}
              >
                <span className="font-mono text-[11px] mt-0.5 text-blue-400 shrink-0">
                  {file.name.endsWith('.h')
                    ? '.h'
                    : file.name.endsWith('.c')
                      ? '.c'
                      : file.name.endsWith('.ini')
                        ? '.ini'
                        : file.name.endsWith('.rc')
                          ? '.rc'
                          : file.name.endsWith('.bat')
                            ? '.bat'
                            : 'file'}
                </span>
                <div className="min-w-0 flex-1">
                  <div className="font-mono font-medium text-slate-200 truncate">
                    {file.name}
                  </div>
                  <div className="text-[11px] text-slate-400 truncate mt-0.5">
                    {file.description}
                  </div>
                </div>
              </button>
            );
          })}

          {/* Encadré d'assurance technique */}
          <div className="mt-4 p-3 bg-slate-900/50 border border-slate-800/80 rounded-xl space-y-2">
            <div className="flex items-center gap-1.5 text-xs font-semibold text-emerald-400">
              <ShieldCheck className="w-3.5 h-3.5" />
              <span>Garanties Techniques</span>
            </div>
            <ul className="text-[11px] text-slate-400 space-y-1 leading-relaxed">
              <li>• Zéro dépendance externe (pas de libcurl ni de libcjson)</li>
              <li>• API WinINet native Windows pour le HTTPS</li>
              <li>• Double-buffering GDI sans scintillement</li>
              <li>• Mutex système d'instance unique</li>
            </ul>
          </div>
        </div>

        {/* Affichage du code source (9 colonnes) */}
        <div className="md:col-span-9 flex flex-col bg-slate-950">
          {/* Barre supérieure du fichier sélectionné */}
          <div className="flex items-center justify-between px-5 py-3 border-b border-slate-800/80 bg-slate-900/40">
            <div className="flex items-center gap-3">
              <span className="font-mono text-xs font-semibold text-slate-200">
                {selectedFile.path}
              </span>
              <span className="text-xs text-slate-500">·</span>
              <span className="text-xs text-slate-400">
                {selectedFile.description}
              </span>
            </div>

            <button
              onClick={handleCopy}
              className="flex items-center gap-1.5 px-3 py-1.5 text-xs font-medium bg-slate-800 hover:bg-slate-700 text-slate-200 border border-slate-700 rounded-lg transition-colors cursor-pointer"
            >
              {copied ? (
                <>
                  <Check className="w-3.5 h-3.5 text-emerald-400" />
                  <span className="text-emerald-400">Copié !</span>
                </>
              ) : (
                <>
                  <Copy className="w-3.5 h-3.5" />
                  <span>Copier le fichier</span>
                </>
              )}
            </button>
          </div>

          {/* Contenu avec numérotation de lignes */}
          <div className="p-4 overflow-auto max-h-[580px] font-mono text-xs text-slate-300 leading-relaxed bg-[#0c1017]">
            <pre className="flex">
              {/* Colonne numéros de ligne */}
              <div
                className="select-none text-slate-600 text-right pr-4 border-r border-slate-800 shrink-0 font-mono"
                aria-hidden="true"
              >
                {selectedFile.content.split('\n').map((_, i) => (
                  <div key={i}>{i + 1}</div>
                ))}
              </div>

              {/* Contenu du code */}
              <div className="pl-4 min-w-0 flex-1 overflow-x-auto text-slate-200 font-mono">
                {selectedFile.content}
              </div>
            </pre>
          </div>
        </div>
      </div>
    </div>
  );
};
