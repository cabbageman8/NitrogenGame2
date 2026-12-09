#!/bin/bash

# Launch build container in konsole tab
konsole --new-tab -p tabTitle="Build Container" -e bash -c "docker compose up; exec bash" &

# Launch build server in konsole tab
konsole --new-tab -p tabTitle="Build Server" -e bash -c "PORT=8081 python build_server.py; exec bash" &

# Launch ollama in konsole tab
konsole --new-tab -p tabTitle="Ollama" -e bash -c "ollama serve; exec bash" &

# Wait for all tabs to be closed
wait
