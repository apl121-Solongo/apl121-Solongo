import os
from pathlib import Path
import psutil
from ollama import chat

MODEL = "llama3.2"

# Jarvis can only touch files inside this folder
ROOT = (Path.home() / "jarvis_test").resolve()
ROOT.mkdir(exist_ok=True)


def safe(path: str) -> Path:
    full = (ROOT / path).resolve()
    if not full.is_relative_to(ROOT):
        raise ValueError("That path is outside the test folder.")
    return full


def list_files() -> str:
    """List all files and folders in the test folder."""
    items = [str(p.relative_to(ROOT)) for p in ROOT.rglob("*")]
    return "\n".join(items) or "The folder is empty."


def create_folder(path: str) -> str:
    """Create a folder.

    Args:
        path: Folder path inside the test folder, for example "photos"
    """
    safe(path).mkdir(parents=True, exist_ok=True)
    return f"Created folder {path}"


def create_file(path: str, content: str) -> str:
    """Create a new text file. It never overwrites an existing file.

    Args:
        path: File path inside the test folder
        content: Text to write in the file
    """
    with safe(path).open("x", encoding="utf-8") as f:
        f.write(content)
    return f"Created file {path}"


def move_file(source: str, destination: str) -> str:
    """Move or rename a file.

    Args:
        source: Current file path inside the test folder
        destination: New file path, including the file name
    """
    src, dst = safe(source), safe(destination)
    if dst.exists():
        return "Not moved: something already exists at the destination."
    if input(f"  Move {source} -> {destination}? (y/n) ").lower() != "y":
        return "The user said no."
    dst.parent.mkdir(parents=True, exist_ok=True)
    src.rename(dst)
    return f"Moved {source} to {destination}"


def system_status() -> str:
    """Show CPU, memory and disk usage, and the 5 programs using the most memory."""
    memory = psutil.virtual_memory()
    disk = psutil.disk_usage(Path.home().anchor)
    programs = [p.info for p in psutil.process_iter(["name", "memory_info"])
                if p.info["memory_info"]]
    programs.sort(key=lambda p: p["memory_info"].rss, reverse=True)
    top = ", ".join(f"{p['name']} {p['memory_info'].rss / 1024**2:.0f} MB"
                    for p in programs[:5])
    return (f"CPU: {psutil.cpu_percent(interval=1)}% used\n"
            f"Memory: {memory.percent}% used of {memory.total / 1024**3:.1f} GB\n"
            f"Disk: {disk.free / 1024**3:.1f} GB free\n"
            f"Top programs: {top}")


# To allow another app, add a line here
APPS = {
    "notepad": "notepad.exe",
    "calculator": "calc.exe",
    "paint": "mspaint.exe",
    "file explorer": "explorer.exe",
    "settings": "ms-settings:",
}


def open_app(name: str) -> str:
    """Open an app on the computer.

    Args:
        name: One of: notepad, calculator, paint, file explorer, settings
    """
    app = APPS.get(name.strip().lower())
    if not app:
        return f"Not allowed. I can open: {', '.join(APPS)}"
    os.startfile(app)
    return f"Opened {name}"


TOOLS = {f.__name__: f for f in (list_files, create_folder, create_file, move_file, system_status, open_app)}

messages = [{
    "role": "system",
    "content": "You are Jarvis, an assistant that manages files in one folder "
               "reports the computer's status and opens apps. "
               "Use the tools. Call list_files before organizing. "
               "Never claim you did something unless a tool result confirms it.",
}]

print(f"Jarvis is ready. Folder: {ROOT}\nType 'exit' to quit.")

while True:
    text = input("\nYou: ").strip()
    if text.lower() == "exit":
        break
    messages.append({"role": "user", "content": text})

    for _ in range(15):  # limit on steps for one command
        reply = chat(model=MODEL, messages=messages, tools=list(TOOLS.values())).message
        messages.append(reply)

        if not reply.tool_calls:
            print("Jarvis:", reply.content)
            break

        for call in reply.tool_calls:
            name, args = call.function.name, call.function.arguments
            print(f"  [tool] {name} {args}")
            try:
                result = TOOLS[name](**args)
            except Exception as error:
                result = f"Error: {error}"
            messages.append({"role": "tool", "tool_name": name, "content": result})
