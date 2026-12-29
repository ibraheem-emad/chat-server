# Chat server protocol

Every message is one line of text ending in `\n`, at most 1024 bytes, names are 1 to 16 letters, digits or underscores.
New users enter the room `lobby`.

## Commands

| Client sends    | Client gets     | Others get                                                         |
|-----------------|-----------------|--------------------------------------------------------------------|
| `NAME sara`     | `OK name sara`  | `JOINED lobby sara`                                                |
| `JOIN games`    | `OK join games` | Old room: `LEFT lobby sara`<br>New room: `JOINED games sara`       |
| `MSG hello`     | `OK msg`        | `MSG games sara hello`                                             |
| `PRIV omar hi`  | `OK priv`       | Only omar: `PRIV sara hi`                                          |
| `QUIT`          | `OK bye`        | `LEFT games sara`                                                  |

## Errors

An error is `ERR` and a code, for example `ERR name_taken`.

| Code              | Meaning                                  |
|-------------------|------------------------------------------|
| `bad_name`        | The name breaks the naming rule          |
| `name_taken`      | Someone else is using this name          |
| `already_named`   | You already have a name                  |
| `need_NAME`       | Choose a name with `NAME` first          |
| `bad_room`        | The room name is not valid               |
| `no_such_user`    | Nobody with that name is connected       |
| `empty`           | The command or its text is missing       |
| `too_long`        | The line is over 1024 bytes              |
| `unknown_command` | The first word is not a known command    |