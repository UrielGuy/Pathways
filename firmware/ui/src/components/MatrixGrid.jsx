import React from 'react';

export default function MatrixGrid({ cells, cols, rows, onCellClick, disabled, highlight }) {
  const total = cols * rows;
  return (
    <div
      className="grid gap-1.5 sm:gap-2 select-none"
      style={{ gridTemplateColumns: `repeat(${cols}, minmax(0, 1fr))` }}
    >
      {Array.from({ length: total }, (_, i) => {
        const isRight = cells?.[i] === '1';
        const hl = highlight?.[i];
        return (
          <button
            key={i}
            disabled={disabled}
            onClick={() => onCellClick?.(i)}
            title={`Cell ${i} · servo ${i + 1}`}
            className={[
              'relative aspect-square rounded-lg flex items-center justify-center',
              'border transition-all duration-300 will-change-transform',
              isRight
                ? 'bg-emerald-500/15 border-emerald-400/40 text-emerald-300'
                : 'bg-sky-500/15 border-sky-400/40 text-sky-300',
              hl === false ? 'ring-2 ring-rose-500/80 ring-offset-1 ring-offset-zinc-900' : '',
              disabled ? 'cursor-default opacity-90' : 'hover:scale-[1.08] hover:brightness-125 cursor-pointer',
            ].join(' ')}
          >
            <span
              className="text-xl sm:text-2xl font-bold transition-transform duration-300"
              style={{ transform: isRight ? 'rotate(180deg)' : 'rotate(0deg)' }}
            >
              ←
            </span>
          </button>
        );
      })}
    </div>
  );
}
