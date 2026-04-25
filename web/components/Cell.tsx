'use client';

interface Props {
  state: 'empty' | 'black' | 'white';
  isLegal: boolean;
  onClick: () => void;
}

export default function Cell({ state, isLegal, onClick }: Props) {
  return (
    <button
      onClick={onClick}
      disabled={!isLegal && state === 'empty'}
      className="w-full h-full flex items-center justify-center focus:outline-none"
      aria-label={state === 'empty' ? (isLegal ? '着手可能' : '') : state}
    >
      {state !== 'empty' && (
        <div
          className={[
            'w-[80%] h-[80%] rounded-full shadow-md transition-transform duration-150',
            state === 'black' ? 'bg-zinc-900' : 'bg-white',
          ].join(' ')}
        />
      )}
      {state === 'empty' && isLegal && (
        <div className="w-[30%] h-[30%] rounded-full bg-white/30" />
      )}
    </button>
  );
}
