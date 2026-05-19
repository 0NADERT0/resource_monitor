#!/bin/bash
set -e
set -o pipefail

echo "PC Resource Monitor - Setup & Run Script"
echo "==========================================="

if [ ! -f "README.md" ] || [ ! -d "backend" ] || [ ! -d "frontend" ]; then
    echo "Error: Run this script from the project root directory."
    exit 1
fi

echo "Installing system dependencies..."
sudo apt update -qq
sudo apt install -y build-essential cmake libssl-dev git wget curl

if ! command -v node &>/dev/null || [[ $(node -v | cut -d'v' -f2 | cut -d'.' -f1) -lt 18 ]]; then
    echo "Installing Node.js 20 LTS via NodeSource..."
    curl -fsSL https://deb.nodesource.com/setup_20.x | sudo -E bash -
    sudo apt install -y nodejs
else
    echo "Node.js $(node -v) already installed."
fi


echo "Building Frontend..."
cd frontend
npm install --silent
npm run build
cp -f src/index.html dist/ 2>/dev/null || true
cp -f src/style.css dist/ 2>/dev/null || true
cd ..

echo "⚙️  Preparing Backend dependencies..."
mkdir -p backend/include
if [ ! -f backend/include/httplib.h ]; then
    echo "📥 Downloading cpp-httplib (stable v0.15.3)..."
    wget -q -O backend/include/httplib.h https://raw.githubusercontent.com/yhirose/cpp-httplib/v0.15.3/httplib.h
fi

echo "🔨 Building Backend..."
mkdir -p backend/build
cd backend/build
cmake .. -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
cd ../..

echo "==========================================="
echo "Build complete!"
echo "Starting server on http://localhost:8080"
echo "Press Ctrl+C to stop."
echo "==========================================="

exec ./backend/build/monitor_server