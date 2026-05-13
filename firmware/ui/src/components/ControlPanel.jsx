import React, { useState } from 'react';
import { api } from '../api';

export default function ControlPanel({ state }) {
  const [saving, setSaving] = useState(false);
  const [saveName, setSaveName] = useState('');

  const isManual = state.mode === 'manual';
  const transitioning = !!state.animator?.transitioning;

  async function toggleMode() {
    await api.setMode(isManual ? 'auto' : 'manual');
  }

  async function saveCurrent(e) {
    e?.preventDefault();
    const name = saveName.trim();
    if (!name) return;
    setSaving(true);
    try {
      await api.saveMatrix(name);
      setSaveName('');
    } finally {
      setSaving(false);
    }
  }

  return (
    <section className="card">
      <h2 className="card-title">Controls</h2>

      <div className="flex flex-wrap items-center gap-2 mb-4">
        <button
          className={isManual ? 'btn-primary' : 'btn'}
          onClick={toggleMode}
        >
          {isManual ? '● Manual' : 'Auto'}
        </button>
        <span className="text-xs text-zinc-500">
          {isManual
            ? 'Animations paused — edit cells directly.'
            : transitioning
              ? `Transition: ${state.animator.transitionName}`
              : `Next event in ${Math.max(0, state.animator.nextEventInMs)}ms`}
        </span>
      </div>

      <div className="grid grid-cols-2 gap-2 mb-4">
        <button className="btn" onClick={() => api.setAll('left')}>
          <span className="text-sky-300">←</span> All Left
        </button>
        <button className="btn" onClick={() => api.setAll('right')}>
          All Right <span className="text-emerald-300">→</span>
        </button>
      </div>

      {isManual && (
        <form onSubmit={saveCurrent} className="flex gap-2 pt-3 border-t border-zinc-800">
          <input
            type="text"
            placeholder="Save current as…"
            className="input flex-1"
            value={saveName}
            onChange={(e) => setSaveName(e.target.value)}
            maxLength={32}
          />
          <button className="btn-primary" disabled={saving || !saveName.trim()}>
            Save
          </button>
        </form>
      )}
    </section>
  );
}
