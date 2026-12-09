# NPC microphone dialogue — Windows prototype

This is a Windows microphone prototype with built-in Gemini text conversation. The microphone is explicitly activated; audio stays local.

1. Open the normal NPC interaction menu (right-click or D-pad Up).
2. Press F12 once or click the microphone status button.
3. Speak a question, for example “Hello”, “Any news?”, “What are you doing?”, “Do you trust me?”, or “What quests are available?”
4. The NPC answers with the installed Windows SAPI voice. Recognition pauses while the response plays, then automatically resumes; no sustained key hold.
5. Say “goodbye”, click the mic button again, press F12, select a menu action or close the NPC menu to stop.

The mic starts off by default, is never auto-enabled or persisted, and is scoped to the focused resident. The game closes capture on loss of foreground focus, pause, invalid NPC/hero, context change, or end play; a core ticker checks those conditions even while the world is paused. No application audio files or cloud speech recognition. Optional generated text responses require a configured personal Gemini key. Recognition needs an installed compatible Windows desktop speech recognizer, default microphone, voice, and microphone permissions. Language/accent recognition is not guaranteed. Non-Windows builds retain the normal dialogue menu. The fallback response is topic-based, not free-form intelligence; captions show a compact preview, with the full reply available to UI via GetResidentVoiceCaption.

Spoken questions are read-only: no purchase, inventory transfer, moral choice, quest acceptance, or progression action. Those still use existing explicit menu confirmations. The prototype chooses an installed Windows desktop voice by resident identity and varies speaking rate with the current mood at session start. Voice variety depends on installed voices; this is not custom character voice acting. Existing NPCs accessible through the resident context are supported by the design; hostile combat-only bosses do not acquire a new conversation entry point.

## Contextual local dialogue
Ask for the NPC's name, home, feelings, or say thanks. Say “repeat” to hear the last reply or “tell me more” to revisit the last recognized topic (news may add the resident's recent banter). The active topic context resets when the microphone session ends. Up to 64 live residents can recall their last substantive topic across repeat visits within the same player pawn. Say “Do you remember me?” or “Forget our conversation.” The recall cache uses weak actor identity, evicts old entries, and clears on checkpoint restoration, respawn or teardown. No raw player transcript is retained. Ordinary conversation remains transient; an explicitly saved topic is handled separately. Other responses remain read-only and topic based. Installed voice selection can fall back to the system default.

## Hardening and portable verification
Recognition is disabled before connecting the input device. After synthesis, queued recognition events must drain and a short output tail must pass before listening resumes; a 60-second playback watchdog stops a stuck session. There is no time limit on listening. Stop via “goodbye”, “stop listening”, “mute microphone”, F12 or the mic button. Forgetting requires an explicit full phrase such as “forget our conversation”; mentioning goodbye or saying “do not forget our quest” does not stop or clear memory. Say “help” or “what can I ask?” for spoken guidance. Other gameplay menus and respawn/load prevent voice activation. Topic memory commits only when synthesis accepts the reply. Portable C++ policy tests run in the existing CI living AI regression gate; they cannot prove Windows microphone or audio behavior.

## Optional durable topic recall
With a named campaign resident, say “remember this conversation” after a substantive topic. This saves only a bounded topic code and the existing authored resident ID in the character's ordinary save; no recording, transcript, or generated reply is saved. Ask “Do you remember me?” after relaunch to recall it. “Forget our conversation” attempts to remove both session recall and the durable topic. If the world save fails, the NPC reports that durable deletion failed rather than promising deletion. Ambient visitors and preview worlds have session-only recall. Old saves default to no saved topics; corrupted or unknown optional topic entries are ignored, and checkpoint restoration does not roll back the pawn's current durable topic ledger. This is not automatic long-term conversational memory.

## Built-in Google Gemini NPC intelligence (default)
The MoonfallGemini runtime plugin is enabled in the UE project and compiled with the game. No Python process, Ollama installation, launch flag, or Google Speech-to-Text service is required. Windows SAPI recognizes and speaks audio locally. Gemini receives only unmatched recognized text, bounded character facts, and the last three generated text exchanges. Known game facts, voice commands, quest/trade confirmation and world progression stay native. The game keeps transcripts in memory during the session, not on disk; the Google service may retain or process submitted text according to its terms. The F12 header labels cloud text mode. Do not speak private information; usage may incur charges.

### One-time private Windows setup
1. Revoke any previously disclosed key and create a new Gemini API key at https://aistudio.google.com/apikey.
2. Open Windows Credential Manager, choose Windows Credentials, then Add a generic credential.
3. Set Internet or network address to `Moonfall/Gemini`, user name to `Gemini`, and password to your own replacement API key. Save it.
4. Start Moonfall normally. Open a supported NPC interaction and press F12 or click the microphone button. No AI-provider launch flag is needed.
5. To revoke local access, remove that generic credential from Windows Credential Manager and revoke the key in AI Studio if necessary.

This is a personal bring-your-own-key desktop integration, not a secure publisher-key distribution scheme: a running game must access its own user's key in memory. Never include a shared developer API key in source, config, packages or installer. For distribution with a publisher-funded credential, a separately operated authenticated server-side broker is required. The plugin uses native WinHTTP over HTTPS to the fixed Gemini host and disables redirects/cookies/automatic auth. It applies a single in-flight request gate, bounded payload/response, a 25-second gameplay watchdog and worker timeouts. Closing the session cancels delivery and prevents subsequent requests from stacking while a worker is still finishing; already submitted Google calls may finish or incur charges. Missing credentials or cloud failures retain the native offline dialogue. Default model is gemini-3.5-flash-lite. Actual Windows Credential Manager, live API, microphone and packaging tests remain outstanding.

## Character and divine lore grounding
The Gemini model receives role-specific speaking guidance, current mood, current activity, settlement and bounded authored greeting. The existing four council participants have separately identified Z, Nyra, Morvella and Dom speech styles, live family bonds and canonical reactions to defeated relatives. Council identity is validated against the actual living participant rather than its display name. Defeated gods are unavailable; voice interaction does not unlock testimony, grant rewards, alter relationships, expose undiscovered testimony, or create a new boss interaction. Installed system voice selection varies by verified god identity, but unique custom character voices are not guaranteed. Generative outputs may still be inaccurate.

## Offline divine questions
At the existing living council, ask “Tell me about Nyra,” “Do you know Zee?”, “How is Dom?”, “Tell me about your family,” “Who has fallen?” or “What is the council?” The NPC reads authoritative family state even without Gemini. “Tell me more” revisits the last native divine question with relationship details; “repeat” replays its spoken answer. Explicit microphone and memory controls take priority. No sealed testimony is disclosed or unlocked by these read-only questions; the existing authored menu remains responsible for quest progression. This does not add conversations with hostile combat bosses.

## Natural spoken questions (offline)
Residents recognize additional complete conversational phrases without requiring a cloud reply: “Who are you?”, “How are you doing?”, “Where do you live?”, “What's happening?”, “What are you up to?”, “What do you think of me?”, “Do you need help?”, “Go on”, “What did you say?” and “Have we met before?” These route to existing live read-only answers, contextual follow-ups and repeat/recall. At the living council, natural introductions use authoritative divine identity lore. Exact microphone and memory commands still take priority. Unknown questions retain existing optional model/fallback behavior; these aliases are not general-purpose offline language understanding.

## Conversation continuity and muted recognition
Additional offline greetings, courtesy, natural questions, recall and follow-up phrases are supported. Exact control matching rejects digits and unexpected symbols rather than silently deleting them. English ASCII normalization remains a deliberate limitation. Small talk, help, repetition, recall and failed or unknown questions preserve the last substantive conversation source; successful generative replies replace stale native follow-up context. Explicit forgetting still clears it. While the Gemini model is responding, SAPI remains muted and queued recognition events are discarded, never dispatched as new input. Playback retains its existing bounded watchdog and output-tail rearm. These changes do not add microphone wake words, interruption during playback, or gameplay execution by speech.

## Native acceptance gate
- Compile and package UE 5.4 Win64 with the Windows SDK; exercise actual microphone permission, missing/default recognizer, and audio output.
- Verify F12 and pointer toggles, automatic re-listen, no speech feedback loop, pause/alt-tab, leaving range, destroyed NPC, hero defeat and level teardown. Confirm speech stops and microphone is released.
- Confirm ordinary quests, trade, keyboard/controller input and accessibility are unchanged.
- Measure the initial speech-engine startup and teardown latency; Windows COM initialization currently occurs on the game thread at explicit start, and may hitch.
- Verify full keyboard/mouse/controller fallback, caption readability and screen scaling.

