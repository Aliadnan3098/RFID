/**
 * RFID Access Dashboard - Local Development Server & Hardware Gateway
 * Serves the modern Web Serial dashboard on http://localhost:3000
 */

const http = require('http');
const fs = require('fs');
const path = require('path');

const PORT = process.env.PORT || 3000;
const PUBLIC_INDEX = path.join(__dirname, 'index.html');
const ARDUINO_FILE = path.join(__dirname, 'arduino', 'rfid_mfrc522_dashboard.ino');

const server = http.createServer((req, res) => {
  // CORS Headers
  res.setHeader('Access-Control-Allow-Origin', '*');
  res.setHeader('Access-Control-Allow-Methods', 'GET, POST, OPTIONS');
  res.setHeader('Access-Control-Allow-Headers', 'Content-Type');

  if (req.method === 'OPTIONS') {
    res.writeHead(204);
    res.end();
    return;
  }

  // 1. Serve Main Dashboard
  if (req.url === '/' || req.url === '/index.html') {
    fs.readFile(PUBLIC_INDEX, 'utf8', (err, data) => {
      if (err) {
        res.writeHead(500, { 'Content-Type': 'text/plain' });
        res.end('Error loading index.html: ' + err.message);
        return;
      }
      res.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8' });
      res.end(data);
    });
    return;
  }

  // 2. Serve Arduino Firmware Sketch directly
  if (req.url === '/arduino' || req.url === '/arduino/rfid_mfrc522_dashboard.ino') {
    fs.readFile(ARDUINO_FILE, 'utf8', (err, data) => {
      if (err) {
        res.writeHead(404, { 'Content-Type': 'text/plain' });
        res.end('Arduino sketch file not found.');
        return;
      }
      res.writeHead(200, { 'Content-Type': 'text/plain; charset=utf-8' });
      res.end(data);
    });
    return;
  }

  // 3. Health & Status endpoint
  if (req.url === '/api/status' && req.method === 'GET') {
    res.writeHead(200, { 'Content-Type': 'application/json' });
    res.end(JSON.stringify({
      status: 'ONLINE',
      system: 'RFID Access Controller Hub',
      version: '3.0.0',
      webSerialSupported: true,
      timestamp: new Date().toISOString()
    }));
    return;
  }

  // 404 handler
  res.writeHead(404, { 'Content-Type': 'text/plain' });
  res.end('Not Found');
});

server.listen(PORT, () => {
  console.log(`=================================================================`);
  console.log(`  RFID ACCESS CONTROLLER DASHBOARD`);
  console.log(`  Local URL      : http://localhost:${PORT}`);
  console.log(`  Arduino Sketch : http://localhost:${PORT}/arduino`);
  console.log(`  Status API     : http://localhost:${PORT}/api/status`);
  console.log(`=================================================================`);
  console.log(`  Tip: Open Google Chrome or Microsoft Edge for native USB Web Serial!`);
});
