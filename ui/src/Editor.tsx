// The editor, in the plugin's WebView and in the demo
import { memo, useState } from 'react';
import { ActivationBar } from '@samplerealm/modules/editor/ActivationBar.tsx';
import { EditorRootContext } from '@samplerealm/modules/editor/editorRoot.ts';
import { HeaderBar, type HeaderLayout } from '@samplerealm/modules/editor/HeaderBar.tsx';
import { LabeledSlider, rotaryRadius } from '@samplerealm/modules/editor/LabeledSlider.tsx';
import { centred, layOutAboveLabel } from '@samplerealm/modules/editor/layout.ts';
import { LevelMeter, PREFERRED_WIDTH } from '@samplerealm/modules/editor/LevelMeter.tsx';
import { useManual } from '@samplerealm/modules/editor/ManualOverlay.tsx';
import { usePrompt } from '@samplerealm/modules/editor/PromptOverlay.tsx';
import manualText from '../../Assets/Manual.md?raw';
import { Backdrop } from './Backdrop.tsx';
import type { PluginBackend } from './backend.ts';
import { LevelRipples } from './LevelRipples.tsx';
import { OrbKnob } from './OrbKnob.tsx';

// As editorWidth and editorHeight in PluginProcessor.cpp
export const EDITOR_WIDTH = 440;
export const EDITOR_HEIGHT = 312;

const HEADER_LAYOUT: HeaderLayout = {
  height: 44,
  edge: 12,
  titleWidth: 128,
  titleHeight: 18,
  gap: 12,
  controlsHeight: 24,
  meterWidth: PREFERRED_WIDTH,
  meterInset: 4,
};

const CONTENT_HEIGHT = EDITOR_HEIGHT - HEADER_LAYOUT.height;

const KNOB_AREA = { width: 140, height: 190 };

const knobLeft = centred(EDITOR_WIDTH, KNOB_AREA.width);
const knobTop = centred(CONTENT_HEIGHT, KNOB_AREA.height);

const knob = layOutAboveLabel(KNOB_AREA.width, KNOB_AREA.height).control;
const knobCentre = { left: knobLeft + knob.left + knob.width / 2, top: knobTop + knob.top + knob.height / 2 };
// As far as the nearer of the content's top and bottom
const RIPPLES_SIZE = 2 * Math.min(knobCentre.top, CONTENT_HEIGHT - knobCentre.top);

interface EditorProps {
  backend: PluginBackend;
  // Only in a plugin licensed by Moonbase: shows its panel in place of the page
  showLicence?: () => void;
}

export const Editor = memo(function Editor({ backend, showLicence }: EditorProps) {
  const [root, setRoot] = useState<HTMLDivElement | null>(null);
  const { prompt, overlay } = usePrompt();
  const manual = useManual(manualText);

  return (
    <EditorRootContext.Provider value={root}>
      <div ref={setRoot} className="relative bg-background" style={{ width: EDITOR_WIDTH, height: EDITOR_HEIGHT }}>
        <Backdrop width={EDITOR_WIDTH} height={EDITOR_HEIGHT} />
        <div className="absolute inset-x-0" style={{ top: HEADER_LAYOUT.height, height: CONTENT_HEIGHT }}>
          <div className="absolute -translate-1/2" style={knobCentre}>
            <LevelRipples backend={backend} size={RIPPLES_SIZE} knobRadius={rotaryRadius(knob.width, knob.height)} />
          </div>
          <div className="absolute" style={{ left: knobLeft, top: knobTop }}>
            <LabeledSlider
              backend={backend}
              id="masterGain"
              label="GAIN"
              width={KNOB_AREA.width}
              height={KNOB_AREA.height}
              rotary={OrbKnob}
              labelClassName="tracking-[0.25em] text-fg/75"
            />
          </div>
        </div>
        <HeaderBar
          title="JUCE STARTER"
          width={EDITOR_WIDTH}
          layout={HEADER_LAYOUT}
          backend={backend}
          prompt={prompt}
          showManual={manual.showManual}
          meter={({ left, top, width, height }) => <LevelMeter backend={backend} x={left} y={top} width={width} height={height} />}
          ownMenuItems={showLicence && (() => [{ kind: 'item', label: 'Licence', onSelect: showLicence }])}
        />
        {backend.activation && <ActivationBar activation={backend.activation} width={EDITOR_WIDTH} prompt={prompt} />}
        {overlay}
        {manual.overlay}
      </div>
    </EditorRootContext.Provider>
  );
});
