// The night sky behind the editor. Still, so it costs nothing once drawn
import { memo } from 'react';

const STAR_COUNT = 90;

// The same sky every time
function seededRandom(seed: number) {
  let state = seed;
  return () => {
    state = (state * 1664525 + 1013904223) % 4294967296;
    return state / 4294967296;
  };
}

function scatterStars(width: number, height: number) {
  const random = seededRandom(7);
  return Array.from({ length: STAR_COUNT }, () => ({
    x: random() * width,
    y: random() * height,
    radius: 0.25 + random() * random() * 0.9,
    opacity: 0.15 + random() * 0.55,
  }));
}

const NEBULA = [
  'radial-gradient(60% 70% at 18% 30%, color-mix(in oklab, var(--color-accent) 22%, transparent), transparent)',
  'radial-gradient(55% 65% at 85% 75%, color-mix(in oklab, var(--color-thumb) 20%, transparent), transparent)',
  'radial-gradient(90% 90% at 50% 50%, transparent 55%, color-mix(in oklab, black 45%, transparent))',
].join(', ');

export const Backdrop = memo(function Backdrop({ width, height }: { width: number; height: number }) {
  return (
    <div className="pointer-events-none absolute inset-0" style={{ backgroundImage: NEBULA }} aria-hidden>
      <svg width={width} height={height}>
        {scatterStars(width, height).map((star, index) => (
          <circle key={index} cx={star.x} cy={star.y} r={star.radius} fill="var(--color-fg)" opacity={star.opacity} />
        ))}
      </svg>
    </div>
  );
});
