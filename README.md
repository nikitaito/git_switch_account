# GitSwitch

A lightweight C++ CLI to switch between multiple GitHub accounts and commit with any of them from an interactive menu.

## Requirements

- Git, available in your `PATH`
- A C++17 compiler

## Build

Linux / macOS:

```bash
g++ -std=c++17 -O2 -o gitswitch gitswitch.cpp
```

Windows (MinGW):

```bash
g++ -std=c++17 -O2 -static -o gitswitch.exe gitswitch.cpp
```

Windows (Visual Studio Developer Command Prompt):

```bash
cl /std:c++17 /EHsc /utf-8 gitswitch.cpp
```

## Install

Windows (PowerShell):

```powershell
mkdir "$HOME\tools" -Force
copy .\gitswitch.exe "$HOME\tools\"
$p = [Environment]::GetEnvironmentVariable("Path", "User")
[Environment]::SetEnvironmentVariable("Path", "$p;$HOME\tools", "User")
```

Restart your terminal afterwards.

Linux / macOS:

```bash
sudo mkdir -p /usr/local/bin
sudo cp gitswitch /usr/local/bin/
```

Tip: if you name the binary `git-account`, you can run it as `git account`.

## Usage

Run it inside a Git repository:

```bash
gitswitch
```

| Key | Action |
|---|---|
| `↑` / `↓` or `k` / `j` | Move |
| `Enter` | Select |
| `q` or `Esc` | Back / quit |

| Menu option | Description |
|---|---|
| `Commit with an account` | Pick an account, stage, commit and optionally push |
| `Switch account` | Change the account for this repository or globally |
| `Add account` | Save a new account |
| `Remove account` | Delete a saved account |
| `Show current identity` | Show the active name and email |
| `Exit` | Quit |

## Adding an account

| Field | Description |
|---|---|
| `Label` | Any name, e.g. `personal` or `uni` (required) |
| `Commit author name` | Name shown on commits (required) |
| `GitHub email` | Email registered on that account (required) |
| `GitHub username` | Your GitHub username |
| `SSH private key path` | Path to the private key, or empty for HTTPS |

## Authentication

### SSH

Create a separate key for each account:

```bash
ssh-keygen -t ed25519 -C "you@example.com" -f ~/.ssh/id_uni
```

Add the contents of `id_uni.pub` to the matching account under **Settings → SSH and GPG keys**, and use an SSH remote:

```bash
git remote set-url origin git@github.com:USERNAME/REPO.git
```

### HTTPS

GitSwitch sets the username for Git Credential Manager, which can be installed with Git for Windows. You may be asked to sign in on your first push.

## Where data is stored

| Data | Location |
|---|---|
| Saved accounts | `.gitswitch_accounts` in your home directory |
| Repository identity | `.git/config` inside the project |
| Global identity | `.gitconfig` in your home directory |

GitSwitch does not store passwords or tokens.

## Troubleshooting

- **`git was not found in PATH`:** install Git and reopen your terminal.
- **`403` or `Permission denied` on push:** check your authentication method and the remote URL (`git remote -v`).
- **Pushing a new branch fails:** run `git push -u origin <branch>`.

## Notes

- Removing an account does not undo settings already written to repositories.
- Answering `y` to staging adds all changes, so review the file list first.
