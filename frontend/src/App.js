import React, { useState, useEffect } from 'react';
import { LineChart, Line, XAxis, YAxis, CartesianGrid, Tooltip, Legend, ResponsiveContainer } from 'recharts';

function App() {
  const [data, setData] = useState([]);
  const [latest, setLatest] = useState(null);

  useEffect(() => {
    const fetchData = async () => {
      try {
        const response = await fetch('http://localhost:3001/api/data');
        const result = await response.json();
        
        setData(result);
        
        if (result.length > 0) {
          setLatest(result[result.length - 1]);
        }
      } catch (error) {
        console.error('Помилка завантаження даних:', error);
      }
    };

    fetchData();
    const interval = setInterval(fetchData, 5000); 
    return () => clearInterval(interval);
  }, []);

  return (
    <div style={{ padding: '30px', fontFamily: 'system-ui, sans-serif', backgroundColor: '#f4f7f6', minHeight: '100vh' }}>
      <h1 style={{ textAlign: 'center', color: '#2c3e50', marginBottom: '40px' }}>
        Моніторинг робочої станції та мікроклімату
      </h1>

      {latest ? (
        <div style={{ display: 'flex', justifyContent: 'center', gap: '20px', marginBottom: '40px', flexWrap: 'wrap' }}>
          <StatusCard title="Температура CPU" value={`${latest.cpuTemp}°C`} color="#e74c3c" />
          <StatusCard title="Температура GPU" value={`${latest.gpuTemp}°C`} color="#e67e22" />
          <StatusCard title="Температура в кімнаті" value={`${latest.roomTemp}°C`} color="#3498db" />
          <StatusCard title="Вологість" value={`${latest.humidity}%`} color="#2ecc71" />
        </div>
      ) : (
        <p style={{ textAlign: 'center' }}>Очікування даних від датчиків...</p>
      )}

      <div style={{ backgroundColor: '#fff', padding: '20px', borderRadius: '12px', boxShadow: '0 4px 15px rgba(0,0,0,0.05)' }}>
        <h3 style={{ textAlign: 'center', color: '#34495e', marginBottom: '20px' }}>Історія показників (Останні 20 записів)</h3>
        <ResponsiveContainer width="100%" height={400}>
          <LineChart data={data} margin={{ top: 5, right: 30, bottom: 5, left: 0 }}>
            <CartesianGrid strokeDasharray="3 3" vertical={false} />
            <XAxis 
              dataKey="timestamp" 
              tickFormatter={(time) => new Date(time).toLocaleTimeString('uk-UA')} 
            />
            <YAxis />
            <Tooltip 
              labelFormatter={(label) => new Date(label).toLocaleTimeString('uk-UA')}
              contentStyle={{ borderRadius: '8px', border: 'none', boxShadow: '0 2px 8px rgba(0,0,0,0.1)' }}
            />
            <Legend />
            <Line type="monotone" dataKey="cpuTemp" stroke="#e74c3c" name="CPU (°C)" strokeWidth={3} dot={{ r: 4 }} activeDot={{ r: 6 }} />
            <Line type="monotone" dataKey="gpuTemp" stroke="#e67e22" name="GPU (°C)" strokeWidth={3} dot={{ r: 4 }} activeDot={{ r: 6 }} />
            <Line type="monotone" dataKey="roomTemp" stroke="#3498db" name="Кімната (°C)" strokeWidth={3} dot={{ r: 4 }} activeDot={{ r: 6 }} />
          </LineChart>
        </ResponsiveContainer>
      </div>
    </div>
  );
}

function StatusCard({ title, value, color }) {
  return (
    <div style={{ 
      backgroundColor: '#fff', 
      padding: '25px', 
      borderRadius: '12px', 
      minWidth: '200px', 
      textAlign: 'center', 
      boxShadow: '0 4px 15px rgba(0,0,0,0.05)', 
      borderBottom: `5px solid ${color}` 
    }}>
      <h4 style={{ margin: '0 0 10px 0', color: '#7f8c8d', fontSize: '14px', textTransform: 'uppercase', letterSpacing: '1px' }}>
        {title}
      </h4>
      <h2 style={{ margin: '0', color: color, fontSize: '36px' }}>
        {value}
      </h2>
    </div>
  );
}

export default App;