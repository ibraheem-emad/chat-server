# Chat server protocol

Every message is one line of text ending in `\n`, at most 1024 bytes, names are 1 to 16 letters, digits or underscores.
New users enter the room `lobby`.

## Commands

| Client sends   | Client gets                   | Others get                               |
|----------------|-------------------------------|------------------------------------------|
| `NAME sara`    | `your username is: sara`      | nothing                                  |
| `JOIN games`   | `you have joined room: games` | People in games: `sara have joined this room` |
| `MSG hello`    | nothing                       | People in the room: `sara(games): hello` |
| `PRIV omar hi` | nothing                       | Only omar: `sara(PRIV): hi`              |
| `QUIT`         | `goodbye sara`                | `sara has left :(`                                  |

## Errors

Every error starts with `(ERR)`.

| Error                                             | When                                    |
|---------------------------------------------------|-----------------------------------------|
| `(ERR) Choose a username with 'NAME' first`       | `MSG`, `PRIV` or `JOIN` without a name  |
| `(ERR) Invalid name`                              | The name breaks the naming rule         |
| `(ERR) Username already taken!`                   | Someone else is using this name         |
| `(ERR) Invalid room name`                         | The room name breaks the naming rule    |
| `(ERR) no user with this username`                | `PRIV` to someone who isn't connected   |
| `(ERR) The line is over 1024 characters limit`    | Line too long, you get disconnected     |
| `(ERR) the first word is not a known command`     | Unknown command                         |