import React, { useState } from 'react';
import { api } from '../api';

export default function Diagnostics({ state }) {
  const [running, setRunning] = useState(false);
  const [result, setResult] = useState(null);
  const { cols, rows } = state.grid;

  async function run() {
    setRunning(true);
    setResult(null);
    try {
      const r = await api.runDiagnostics();
      setResult(r);
    } catch (e) {
      setResult({ error: String(e.message || e) });
    } finally {
      setRunning(false);
    }
  }

  const responsive = result?.responsive;
  const missing = responsive
    ? responsive.map((ok, i) => (ok ? null : i)).filter((v) => v !== null)
    : null;

  return (
    <section className="card">
      <h2 className="card-title">Diagnostics</h2>
      <p className="text-xs text-zinc-500 mb-3">
        Pings every servo. Takes ~1.5s and briefly freezes auto mode.
      </p>
      <button className="btn-primary w-full" onClick={run} disabled={running}>
        {running ? 'Pinging 96 servos…' : 'Run diagnostics'}
      </button>

      {result?.error && (
        <p className="mt-3 text-sm text-rose-400">{result.error}</p>
      )}

      {result && !result.error && (
        <div className="mt-4 space-y-3">
          <div className="text-sm">
            <span className="text-emerald-400 font-semibold">{result.responsiveCount}</span>
            <span className="text-zinc-400"> / {result.totalCells} responsive</span>
          </div>

          <div
            className="grid gap-px"
            style={{ gridTemplateColumns: `repeat(${cols}, 1fr)` }}
          >
            {responsive.map((ok, i) => (
              <div
                key={i}
                title={`Servo ${i + 1}: ${ok ? 'OK' : 'no response'}`}
                className={`aspect-square rounded-sm ${ok ? 'bg-emerald-500/60' : 'bg-rose-500/80'}`}
              />
            ))}
          </div>

          {missing && missing.length > 0 && (
            <details className="text-xs text-zinc-400">
              <summary className="cursor-pointer">
                {missing.length} unresponsive servo{missing.length === 1 ? '' : 's'}
              </summary>
              <p className="mt-2 break-words font-mono">
                IDs: {missing.map((i) => i + 1).join(', ')}
              </p>
            </details>
          )}
        </div>
      )}
    </section>
  );
}
