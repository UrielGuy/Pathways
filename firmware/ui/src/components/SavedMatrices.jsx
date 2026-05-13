import React from 'react';
import { api } from '../api';

export default function SavedMatrices({ state }) {
  const matrices = state.matrices || [];
  const { cols, rows } = state.grid;

  async function handleDelete(name) {
    if (!confirm(`Delete "${name}"?`)) return;
    await api.deleteMatrix(name);
  }

  return (
    <section className="card">
      <h2 className="card-title">Saved matrices ({matrices.length})</h2>
      {matrices.length === 0 && (
        <p className="text-sm text-zinc-500">No saved matrices yet.</p>
      )}
      <ul className="space-y-2">
        {matrices.map((m) => (
          <li
            key={m.name}
            className="flex items-center gap-3 p-2 rounded-lg bg-zinc-950/40 border border-zinc-800/60"
          >
            <Thumbnail cells={m.cells} cols={cols} rows={rows} />
            <span className="flex-1 text-sm truncate" title={m.name}>{m.name}</span>
            <button
              className="btn !px-2 !py-1 text-xs"
              onClick={() => api.loadMatrix(m.name)}
              title="Snap matrix to this layout"
            >
              Load
            </button>
            <button
              className="btn-danger !px-2 !py-1 text-xs"
              onClick={() => handleDelete(m.name)}
              title="Delete this saved matrix"
            >
              ✕
            </button>
          </li>
        ))}
      </ul>
    </section>
  );
}

function Thumbnail({ cells, cols, rows }) {
  // Tiny preview grid so the user can recognize each saved matrix.
  return (
    <div
      className="grid gap-px shrink-0"
      style={{
        gridTemplateColumns: `repeat(${cols}, 1fr)`,
        width: 56,
        height: (56 / cols) * rows,
      }}
    >
      {Array.from({ length: cols * rows }, (_, i) => (
        <div
          key={i}
          className={cells?.[i] === '1' ? 'bg-emerald-400/80' : 'bg-sky-400/80'}
        />
      ))}
    </div>
  );
}
