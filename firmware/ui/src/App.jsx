import React from 'react';
import { useDevice } from './hooks/useDevice';
import { api } from './api';
import MatrixGrid from './components/MatrixGrid';
import ControlPanel from './components/ControlPanel';
import SavedMatrices from './components/SavedMatrices';
import Diagnostics from './components/Diagnostics';
import SettingsPanel from './components/Settings';

export default function App() {
  const { state, connected } = useDevice();

  if (!state) return <Splash connected={connected} />;

  const isManual = state.mode === 'manual';

  return (
    <div className="min-h-full px-4 py-6 md:px-8 md:py-10 max-w-7xl mx-auto">
      <header className="mb-6 flex items-end justify-between gap-4 flex-wrap">
        <div>
          <h1 className="text-3xl md:text-4xl font-bold tracking-tight bg-gradient-to-r from-sky-300 to-emerald-300 bg-clip-text text-transparent">
            Pathways 2
          </h1>
          <p className="text-zinc-400 text-sm mt-1">
            {isManual ? 'Manual mode — direct cell control' :
              state.animator.transitioning
                ? `Auto · ${state.animator.transitionName}`
                : `Auto · next event in ${formatMs(state.animator.nextEventInMs)}`}
          </p>
        </div>
        <ConnectionBadge connected={connected} />
      </header>

      <div className="grid lg:grid-cols-[1fr,360px] gap-6">
        <main className="space-y-4">
          <section className="card">
            <div className="flex items-center justify-between mb-4">
              <h2 className="card-title !mb-0">Display matrix · {state.grid.cols}×{state.grid.rows}</h2>
              <span className="text-xs text-zinc-500">
                {countRight(state.cells)} / {state.cells.length} right
              </span>
            </div>
            <MatrixGrid
              cells={state.cells}
              cols={state.grid.cols}
              rows={state.grid.rows}
              disabled={!isManual}
              onCellClick={(idx) => api.toggleCell(idx)}
            />
            {!isManual && (
              <p className="text-xs text-zinc-500 mt-4">
                Switch to <button className="underline" onClick={() => api.setMode('manual')}>manual</button> mode to edit cells.
              </p>
            )}
          </section>

          <ControlPanel state={state} />
        </main>

        <aside className="space-y-4">
          <SavedMatrices state={state} />
          <Diagnostics state={state} />
          <SettingsPanel state={state} />
        </aside>
      </div>

      <footer className="mt-10 text-center text-xs text-zinc-600">
        Pathways 2 · ESP32 · 96 × SCS0009
      </footer>
    </div>
  );
}

function ConnectionBadge({ connected }) {
  return (
    <div className={`flex items-center gap-2 text-sm ${connected ? 'text-emerald-400' : 'text-amber-400'}`}>
      <span className={`w-2 h-2 rounded-full ${connected ? 'bg-emerald-400 animate-pulse-soft' : 'bg-amber-400'}`} />
      {connected ? 'Live' : 'Reconnecting…'}
    </div>
  );
}

function Splash({ connected }) {
  return (
    <div className="min-h-full flex items-center justify-center">
      <div className="text-zinc-400 text-sm">
        {connected ? 'Loading…' : 'Connecting to device…'}
      </div>
    </div>
  );
}

function countRight(s) {
  let n = 0;
  for (let i = 0; i < s.length; ++i) if (s[i] === '1') n++;
  return n;
}

function formatMs(ms) {
  if (ms <= 0) return 'now';
  if (ms < 1000) return `${ms}ms`;
  return `${(ms / 1000).toFixed(1)}s`;
}
