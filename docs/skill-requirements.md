# Skill Requirements

What a character needs to cast a skill: level, energy and command (leadership). No skill asks for strength or agility.

The server decides every cast. The client checks the same numbers first, so that a skill that can't be cast is grey in the skill list and its tooltip shows what is missing.

- **Where they are**: the *Level*, *Req Energy* and *Req Leadership* columns of the skill files, `Data/Local/<language>/Skill_<language>.bmd`. Edit them with the MuEditor's Skill Editor, in every language's file.
- **What they mean**: exactly what the server asks for. Fire Ball has energy 40 and level 0, so it needs 40 energy and no level.
- **Master skills**: a strengthened skill needs what its own row says, not its base skill's row, as on the server.

`tests/data/server_skill_requirements.csv` lists the server's numbers, and a test compares the skill files with it. When a requirement changes on the server, change the list and the skill files together.

**Original S6 client:** for a skill with a level, the file's energy was a factor. The client worked out the energy as `20 + energy * level * 4 / 100` (10 instead of 20 for knights, 3 instead of 4 for Explosion and Requiem) and also asked for the level itself. That did not match the server: Inferno needed 724 energy and level 88 in the client, against 578 energy and no level on the server.
