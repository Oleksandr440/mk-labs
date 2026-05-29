const express = require('express');
const sqlite3 = require('sqlite3').verbose();
const cors = require('cors');
const fs = require('fs');

const app = express();
const PORT = 3001;

app.use(cors());
app.use(express.json());

const db = new sqlite3.Database('./monitoring.db', (err) => {
    if (err) console.error("Помилка БД:", err.message);
    else console.log("Підключено до SQLite бази даних.");
});

db.run(`CREATE TABLE IF NOT EXISTS sensor_data (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    cpuTemp INTEGER,
    gpuTemp INTEGER,
    roomTemp REAL,
    humidity REAL,
    timestamp DATETIME DEFAULT CURRENT_TIMESTAMP
)`);

app.post('/api/data', (req, res) => {
    const { cpuTemp, gpuTemp, roomTemp, humidity } = req.body;

    const timestamp = new Date().toLocaleString('uk-UA'); 
    const logLine = `${timestamp}, CPU: ${cpuTemp}°C, GPU: ${gpuTemp}°C, Кімната: ${roomTemp}°C, Вологість: ${humidity}%\n`;

    fs.appendFile('sensor_logs.csv', logLine, (err) => {
        if (err) {
            console.error('Помилка запису у файлову систему:', err);
        }
    });
    
    const query = `INSERT INTO sensor_data (cpuTemp, gpuTemp, roomTemp, humidity) VALUES (?, ?, ?, ?)`;
    db.run(query, [cpuTemp, gpuTemp, roomTemp, humidity], function(err) {
        if (err) {
            return res.status(400).json({ error: err.message });
        }
        res.status(201).json({ id: this.lastID, message: "Дані збережено!" });
    });
});

app.get('/api/data', (req, res) => {
    const query = `SELECT * FROM sensor_data ORDER BY timestamp DESC LIMIT 20`;
    db.all(query, [], (err, rows) => {
        if (err) {
            return res.status(400).json({ error: err.message });
        }
        res.json(rows.reverse()); 
    });
});

app.listen(PORT, '0.0.0.0', () => {
    console.log(`Сервер запущено на http://localhost:${PORT}`);
});