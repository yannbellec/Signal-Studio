const fs = require('fs');
const path = require('path');

const inputFile = 'raw_chat_data.json';
const outputDir = 'recovered_chats';

if (!fs.existsSync(outputDir)) {
    fs.mkdirSync(outputDir);
}

function cleanMarkdown(text) {
    if (!text) return '';
    // Basic cleanup of escaping if necessary
    return text.replace(/\\n/g, '\n').replace(/\\"/g, '"');
}

function processHistory() {
    if (!fs.existsSync(inputFile)) {
        console.error(`Error: ${inputFile} not found.`);
        return;
    }
 
    const rawData = JSON.parse(fs.readFileSync(inputFile, 'utf8'));
    let chatCount = 0;

    for (const [key, value] of Object.entries(rawData)) {
        try {
            const parsedValue = JSON.parse(value);
            
            // Cursor Chat History
            if (key.includes('aichat.history')) {
                const conversations = Array.isArray(parsedValue) ? parsedValue : [parsedValue];
                conversations.forEach((conv, index) => {
                    let content = `# Chat: ${key} - ${index}\n\n`;
                    if (conv.tabs) {
                        conv.tabs.forEach(tab => {
                            tab.bubbles?.forEach(bubble => {
                                const role = bubble.type === 'ai' ? 'AI' : 'User';
                                content += `## ${role}\n\n${cleanMarkdown(bubble.text)}\n\n---\n\n`;
                            });
                        });
                    }
                    saveChat('chat', `${index}_${chatCount}`, content);
                    chatCount++;
                });
            }
            
            // Cursor Composer History
            if (key.includes('composer.composerState')) {
                if (parsedValue.allComposers) {
                    parsedValue.allComposers.forEach((comp, index) => {
                        let content = `# Composer: ${comp.name || 'Unnamed'} (${comp.composerId})\n\n`;
                        if (comp.conversation) {
                            comp.conversation.forEach(msg => {
                                const role = msg.role === 'assistant' ? 'AI' : 'User';
                                content += `## ${role}\n\n${cleanMarkdown(msg.content)}\n\n---\n\n`;
                            });
                        }
                        saveChat('composer', `${index}_${chatCount}`, content);
                        chatCount++;
                    });
                }
            }
        } catch (e) {
            // Some keys might not be JSON or have different structures, skip them
        }
    }

    console.log(`Successfully processed ${chatCount} chats into the '${outputDir}' folder.`);
}

function saveChat(prefix, id, content) {
    // Basic filename sanitization
    const filename = `${prefix}_${id}.md`;
    fs.writeFileSync(path.join(outputDir, filename), content);
}

processHistory();



















