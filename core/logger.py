import os
from datetime import datetime


LOG_FILE = "logs/system.log"


def log_message(agent, message):

    os.makedirs("logs", exist_ok=True)

    timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")

    with open(LOG_FILE, "a") as f:
        f.write(f"\n[{timestamp}] [{agent}]\n")
        f.write(f"{message}\n")