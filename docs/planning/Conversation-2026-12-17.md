# Conversation log — 2026-12-17

## Project folder path changed
- User: "we moved the project dir so some thinks may need changing the old one is like: /home/mboot/share-local/DEV/github.com/maarten-boot/mini-daw && claude --resume 050d57eb-…" (typo: "thinks" → "things").
- Old path `/net/192.168.122.1/home/mboot/share-local/DEV/github.com/maarten-boot/mini-daw`, new `/home/mboot/share-local/DEV/github.com/maarten-boot/mini-daw`. The repository has no absolute paths; nothing changed in it. Claude Code's session transcripts and memory were copied to the new project folder under `~/.claude/projects/` so `claude --resume` finds them.

## Todo from the Brisbane session
- The Brisbane project's session (on the user's request) asked for a todo: script / remote command `param <track> <id> <value>` to set a plugin parameter as host automation, plus `params <track>` and a state path. Added to Plan.md as **P38** (todo, no implementation now).
- Brisbane's scripts expect `../mini-daw/build/src/mini-daw` beside the brisbane repo: both repos are still siblings under `…/maarten-boot/`, so that path still works (the binary there is from 2026-11-27).
