# Keyless NPC conversation (Windows)

This draft extends the voice-dialogue branch. With no personal Gemini credential, unmatched voice or typed questions use the local Ollama chat service at 127.0.0.1:11434, model gemma3:4b. Windows in-process speech recognition and local speech playback remain in use; only text, character facts and up to six recent exchanges are sent to the loopback server. Native authored answers and game actions remain authoritative. Local scene requests do not yet support vision. A separately configured Gemini key enables the existing cloud path; remove the key in Optional cloud setup to return to local mode. There is no automatic cloud fallback from a local failure.

## Developer setup (not yet bundled)
1. Install Ollama for Windows from https://ollama.com/download/windows.
2. Run `ollama pull gemma3:4b` once while online. Keep Ollama running locally. Do not expose its port to the network; disable Ollama cloud features for an offline installation.
3. Open Moonfall without a saved Gemini credential. Use F4/CHAT for typed questions or F12 for voice. The existing Windows voice recognizer requires installed local speech resources.
4. Disconnect internet and confirm an unmatched question receives a character-specific answer, then confirm the same via microphone. Stop Ollama and confirm no external request and safe native fallback behavior.

## Limits / acceptance
Fixed loopback address, no proxy, redirects, cookies, credentials or raw audio/image transfer. One in-flight inference, bounded output/context and finite timeout; keep-alive 30 seconds to reduce memory contention. Slow machines may time out on cold start. A local service is a separate trust boundary: verify its provenance and network behavior. Installer integration, model distribution/licensing, local vision, latency and game performance, Windows microphone/assistive input, and native UE5 compilation still require verification. No claim of a finished offline installer.
