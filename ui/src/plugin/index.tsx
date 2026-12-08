import { createRoot } from 'react-dom/client';
import { getNativeFunction } from '@juce-framework/webview';
import { pluginBackend } from '@samplerealm/modules/plugin/pluginBackend.ts';
import { Editor } from '../Editor.tsx';
import './styles.css';

const root = createRoot(document.getElementById('root')!);

// As licenceShow in Source/MoonbaseLicence.cpp, which only a plugin licensed by Moonbase has
const showLicence = () => void getNativeFunction('licenceShow')();

try {
  const licensedByMoonbase = window.__JUCE__.initialisationData.__juce__functions.includes('licenceShow');
  root.render(<Editor backend={pluginBackend()} showLicence={licensedByMoonbase ? showLicence : undefined} />);
} catch (error) {
  console.error(error);
  root.render(<pre className="p-5 text-fg">{`The editor couldn't connect to the plugin.\n${error}`}</pre>);
}
