# NPC microphone dialogue — Windows prototype

This is an opt-in local speech prototype, not a generative NPC AI service.

1. Open the normal NPC interaction menu (right-click or D-pad Up).
2. Press F12 once or click the microphone status button.
3. Speak a question, for example “Hello”, “Any news?”, “What are you doing?”, “Do you trust me?”, or “What quests are available?”
4. The NPC answers with the installed Windows SAPI voice. Recognition pauses while the response plays, then automatically resumes; no sustained key hold.
5. Say “goodbye”, click the mic button again, press F12, select a menu action or close the NPC menu to stop.

The mic starts off by default, is never auto-enabled or persisted, and is scoped to the focused resident. The game closes capture on loss of foreground focus, pause, invalid NPC/hero, context change, or end play; a core ticker checks those conditions even while the world is paused. No application audio files, cloud connection, account or API key. Recognition needs an installed compatible Windows desktop speech recognizer, default microphone, voice, and microphone permissions. Language/accent recognition is not guaranteed. Non-Windows builds retain the normal dialogue menu. The fallback response is topic-based, not free-form intelligence; captions show a compact preview, with the full reply available to UI via GetResidentVoiceCaption.

Spoken questions are read-only: no purchase, inventory transfer, moral choice, quest acceptance, or progression action. Those still use existing explicit menu confirmations. The prototype chooses an installed Windows desktop voice by resident identity and varies speaking rate with the current mood at session start. Voice variety depends on installed voices; this is not custom character voice acting. Existing NPCs accessible through the resident context are supported by the design; hostile combat-only bosses do not acquire a new conversation entry point.

## Contextual local dialogue
Ask for the NPC's name, home, feelings, or say thanks. Say “repeat” to hear the last reply or “tell me more” to revisit the last recognized topic (news may add the resident's recent banter). The active topic context resets when the microphone session ends. Up to 64 live residents can recall their last substantive topic across repeat visits within the same player pawn. Say “Do you remember me?” or “Forget our conversation.” The recall cache uses weak actor identity, evicts old entries, and clears on checkpoint restoration, respawn or teardown. No raw player transcript is retained. Ordinary conversation remains transient; an explicitly saved topic is handled separately. Other responses remain read-only and topic based. Installed voice selection can fall back to the system default.

## Hardening and portable verification
Recognition is disabled before connecting the input device. After synthesis, queued recognition events must drain and a short output tail must pass before listening resumes; a 60-second playback watchdog stops a stuck session. There is no time limit on listening. Stop via “goodbye”, “stop listening”, “mute microphone”, F12 or the mic button. Forgetting requires an explicit full phrase such as “forget our conversation”; mentioning goodbye or saying “do not forget our quest” does not stop or clear memory. Say “help” or “what can I ask?” for spoken guidance. Other gameplay menus and respawn/load prevent voice activation. Topic memory commits only when synthesis accepts the reply. Portable C++ policy tests run in the existing CI living AI regression gate; they cannot prove Windows microphone or audio behavior.

## Optional durable topic recall
With a named campaign resident, say “remember this conversation” after a substantive topic. This saves only a bounded topic code and the existing authored resident ID in the character's ordinary save; no recording, transcript, or generated reply is saved. Ask “Do you remember me?” after relaunch to recall it. “Forget our conversation” attempts to remove both session recall and the durable topic. If the world save fails, the NPC reports that durable deletion failed rather than promising deletion. Ambient visitors and preview worlds have session-only recall. Old saves default to no saved topics; corrupted or unknown optional topic entries are ignored, and checkpoint restoration does not roll back the pawn's current durable topic ledger. This is not automatic long-term conversational memory.

## Optional local generative conversation prototype
Install and run a trusted local Ollama instance with the locally downloaded `qwen2.5:3b` model (for example, `ollama pull qwen2.5:3b`). Launch Moonfall with `-MoonfallLocalAI`. The existing F12/click microphone session is still required. Only unmatched conversational questions are sent as recognized text plus bounded fictional resident facts to the fixed loopback chat API at 127.0.0.1:11434. No audio, game saves, player account data or API key are sent by Moonfall. The trusted local service controls its own logging, networking and model behavior; use local-only configuration. Ordinary game questions, stop/forget/save commands, and confirmed quest and commerce actions remain native. The model has no game tools or mutation callbacks. Replies are capped, spoken as plain text, and may contain inaccuracies despite the lore prompt. Only one asynchronous request is allowed per session; capture pauses during generation and requests time out after 25 seconds or cancel when the session closes. On service failure, the native fallback remains available. No multi-turn model history is stored or sent. Local model performance, native HTTP integration, microphone and packaged Windows execution are unverified.

## Native acceptance gate
- Compile and package UE 5.4 Win64 with the Windows SDK; exercise actual microphone permission, missing/default recognizer, and audio output.
- Verify F12 and pointer toggles, automatic re-listen, no speech feedback loop, pause/alt-tab, leaving range, destroyed NPC, hero defeat and level teardown. Confirm speech stops and microphone is released.
- Confirm ordinary quests, trade, keyboard/controller input and accessibility are unchanged.
- Measure the initial speech-engine startup and teardown latency; Windows COM initialization currently occurs on the game thread at explicit start, and may hitch.
- Verify full keyboard/mouse/controller fallback, caption readability and screen scaling.

## Future provider phase
Add a separately consented generative dialogue provider with bounded lore and quest context, per-NPC personalities and memory, distinct voices, cancellable requests, and a secure server-side credential strategy. No provider integration or cloud audio is included in this PR.
