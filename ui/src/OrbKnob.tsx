// The knob's drawing: a glass orb, with its value as a lit arc round it
import { useId } from 'react';
import {
  arcPath,
  pointAt,
  ROTARY_END,
  ROTARY_START,
  rotaryAngle,
  rotaryRadius,
  type RotaryProps,
} from '@samplerealm/modules/editor/LabeledSlider.tsx';

// The widest first: a glow made of strokes, as a blur filter is redrawn on every move
const ARC_LAYERS = [
  { width: 11, opacity: 0.12 },
  { width: 6, opacity: 0.3 },
  { width: 2.5, opacity: 1 },
];

export function OrbKnob({ width, height, proportion }: RotaryProps) {
  const glass = useId();
  const lit = useId();
  const centreX = width / 2;
  const centreY = height / 2;
  const arcRadius = rotaryRadius(width, height) - 3;
  const orbRadius = arcRadius - 10;
  const valueAngle = rotaryAngle(proportion);
  const valueArc = arcPath(centreX, centreY, arcRadius, ROTARY_START, valueAngle);
  const [tipX, tipY] = pointAt(centreX, centreY, arcRadius, valueAngle);
  const [markStartX, markStartY] = pointAt(centreX, centreY, orbRadius * 0.5, valueAngle);
  const [markEndX, markEndY] = pointAt(centreX, centreY, orbRadius * 0.8, valueAngle);

  return (
    <svg width={width} height={height} aria-hidden>
      <defs>
        <radialGradient id={glass} cx="36%" cy="26%" r="85%">
          <stop offset="0%" stopColor="#8b3bdf" />
          <stop offset="42%" stopColor="#2a1650" />
          <stop offset="100%" style={{ stopColor: 'var(--color-background)' }} />
        </radialGradient>
        <linearGradient id={lit} gradientUnits="userSpaceOnUse" x1={0} y1={0} x2={width} y2={0}>
          <stop offset="0%" style={{ stopColor: 'var(--color-thumb)' }} />
          <stop offset="100%" style={{ stopColor: 'var(--color-accent)' }} />
        </linearGradient>
      </defs>

      <path d={arcPath(centreX, centreY, arcRadius, ROTARY_START, ROTARY_END)} stroke="var(--color-fg)" strokeOpacity={0.12} strokeWidth={2.5} strokeLinecap="round" fill="none" />
      {proportion > 0 &&
        ARC_LAYERS.map((layer) => (
          <path
            key={layer.width}
            d={valueArc}
            stroke={`url(#${lit})`}
            strokeOpacity={layer.opacity}
            strokeWidth={layer.width}
            strokeLinecap="round"
            fill="none"
          />
        ))}

      <circle cx={centreX} cy={centreY} r={orbRadius} fill={`url(#${glass})`} stroke="var(--color-fg)" strokeOpacity={0.22} />
      <ellipse cx={centreX - orbRadius * 0.28} cy={centreY - orbRadius * 0.5} rx={orbRadius * 0.42} ry={orbRadius * 0.2} fill="var(--color-fg)" opacity={0.1} />
      <line x1={markStartX} y1={markStartY} x2={markEndX} y2={markEndY} stroke="var(--color-fg)" strokeWidth={2.5} strokeLinecap="round" />

      <circle cx={tipX} cy={tipY} r={6} fill="var(--color-fg)" opacity={0.2} />
      <circle cx={tipX} cy={tipY} r={2.6} fill="var(--color-fg)" />
    </svg>
  );
}
