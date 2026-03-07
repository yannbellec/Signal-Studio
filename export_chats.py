import sqlite3
import json
import os

def extract_chat_history(db_path, output_file):
    if not os.path.exists(db_path):
        print(f"Error: Database file not found at {db_path}")
        return

    print(f"Connecting to database: {db_path}")
    conn = sqlite3.connect(db_path)
    cursor = conn.cursor()

    # Search for common Cursor/VS Code chat and composer keys
    # workbench.panel.aichat.history is for Chat
    # composer.composerState is for Composer
    search_patterns = ['%chat%', '%composer%', '%ai%']
    all_data = {}

    for pattern in search_patterns:
        query = "SELECT key, value FROM ItemTable WHERE key LIKE ?"
        cursor.execute(query, (pattern,))
        rows = cursor.fetchall()
        for key, value in rows:
            all_data[key] = value

    conn.close()

    with open(output_file, 'w', encoding='utf-8') as f:
        json.dump(all_data, f, indent=4)

    print(f"Extracted {len(all_data)} potential history keys to {output_file}")

if __name__ == "__main__":
    # The path provided in your request
    db_path = r"C:\Users\thesu\AppData\Roaming\Cursor\User\workspaceStorage\808acd3d2b66b2646ba82361a3e9f6cf\state.vscdb"
    output_file = "raw_chat_data.json"
    extract_chat_history(db_path, output_file)



















