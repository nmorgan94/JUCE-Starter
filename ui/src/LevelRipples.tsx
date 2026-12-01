// Web only: rings of light that leave the knob while there is sound, brighter with the output level
import { useEffect, useRef, useState } from 'react';
import { clamp01 } from '@samplerealm/modules/editor/params.ts';
import { ShaderCanvas } from '@samplerealm/modules/editor/ShaderCanvas.tsx';
import { listenerSet, type PluginBackend } from './backend.ts';

const DARK_AT_DB = -48;
const FALL_PER_SECOND = 1.5;
// Levels stop arriving when the audio does
const HEARD_FOR_MS = 100;

// The rings are scaled by the level, so silence is one still frame.
// --color-thumb and --color-accent
const FRAGMENT = `
// time keeps growing: 16 bits of it would move the rings in steps
#ifdef GL_FRAGMENT_PRECISION_HIGH
precision highp float;
#else
precision mediump float;
#endif
uniform vec2 resolution;
uniform float pixelRatio;
uniform float time;
uniform float level;
uniform float knobRadius;

const vec3 purple = vec3(0.659, 0.333, 0.969);
const vec3 pink = vec3(0.925, 0.282, 0.6);

void main() {
  vec2 fromCentre = (gl_FragCoord.xy - 0.5 * resolution) / pixelRatio;
  float beyondKnob = length(fromCentre) - knobRadius;
  float room = 0.5 * resolution.x / pixelRatio - knobRadius;
  float outward = clamp(beyondKnob / room, 0.0, 1.0);
  float fading = 1.0 - outward;

  float haloWidth = 4.0 + 8.0 * level;
  float halo = (0.1 + 0.3 * level) * exp(-beyondKnob * beyondKnob / (haloWidth * haloWidth));

  float wave = 0.5 + 0.5 * sin(beyondKnob * 0.2 - time * 8.0);
  float rings = level * pow(wave, 4.0) * fading * step(0.0, beyondKnob);

  vec3 tint = mix(pink, purple, outward);
  vec3 light = min(tint * (halo + 1.4 * rings) + vec3(0.25 * halo * level), vec3(1.0));
  // Colour brighter than its alpha is not shown by every browser
  gl_FragColor = vec4(light, max(light.r, max(light.g, light.b)));
}
`;

const toLevel = (peak: number) => (peak > 0 ? clamp01(1 - (20 * Math.log10(peak)) / DARK_AT_DB) : 0);

interface LevelRipplesProps {
  backend: Pick<PluginBackend, 'onLevel'>;
  // Square, with the knob at its centre: the rings fade out at its edge
  size: number;
  knobRadius: number;
}

export function LevelRipples({ backend, size, knobRadius }: LevelRipplesProps) {
  const ripples = useRef({ heard: 0, heardAt: 0, level: 0, updatedAt: performance.now(), drawnAtRest: false });
  const [heardSound] = useState(() => listenerSet<[]>());

  useEffect(
    () =>
      backend.onLevel(({ peaks }) => {
        ripples.current.heard = toLevel(Math.max(...peaks));
        ripples.current.heardAt = performance.now();
        if (ripples.current.heard > 0) heardSound.notify();
      }),
    [backend, heardSound]
  );

  const uniforms = () => {
    const state = ripples.current;
    const now = performance.now();
    // No further than a late frame's worth, as after sleeping at rest
    const fallen = state.level - (FALL_PER_SECOND * Math.min(now - state.updatedAt, HEARD_FOR_MS)) / 1000;
    const target = now - state.heardAt < HEARD_FOR_MS ? state.heard : 0;
    state.level = Math.max(target, fallen, 0);
    state.updatedAt = now;

    const atRest = state.level === 0;
    const nothingNew = atRest && state.drawnAtRest;
    state.drawnAtRest = atRest;
    return nothingNew ? null : { level: state.level, knobRadius };
  };

  return (
    <ShaderCanvas
      width={size}
      height={size}
      fragment={FRAGMENT}
      uniforms={uniforms}
      onChange={heardSound.add}
      restingUniforms={{ level: 0, knobRadius }}
    />
  );
}
