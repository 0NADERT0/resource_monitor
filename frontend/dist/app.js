"use strict";
var __awaiter = (this && this.__awaiter) || function (thisArg, _arguments, P, generator) {
    function adopt(value) { return value instanceof P ? value : new P(function (resolve) { resolve(value); }); }
    return new (P || (P = Promise))(function (resolve, reject) {
        function fulfilled(value) { try { step(generator.next(value)); } catch (e) { reject(e); } }
        function rejected(value) { try { step(generator["throw"](value)); } catch (e) { reject(e); } }
        function step(result) { result.done ? resolve(result.value) : adopt(result.value).then(fulfilled, rejected); }
        step((generator = generator.apply(thisArg, _arguments || [])).next());
    });
};
class MonitorApp {
    constructor() {
        this.historyLength = 20;
        this.cpuHistory = [];
        this.pollInterval = null;
        this.initChart();
        this.startPolling();
    }
    initChart() {
        const ctx = document.getElementById('cpuChart');
        if (!ctx)
            return;
        this.cpuChart = new Chart(ctx, {
            type: 'line',
            data: {
                labels: Array(this.historyLength).fill(''),
                datasets: [{
                        label: 'CPU Load %',
                        data: Array(this.historyLength).fill(0),
                        borderColor: '#89b4fa',
                        backgroundColor: 'rgba(137, 180, 250, 0.2)',
                        borderWidth: 2,
                        tension: 0.4,
                        fill: true,
                        pointRadius: 0
                    }]
            },
            options: {
                responsive: true,
                plugins: { legend: { display: false } },
                scales: {
                    y: { beginAtZero: true, max: 100, grid: { color: '#444' } },
                    x: { display: false }
                },
                animation: { duration: 0 }
            }
        });
    }
    fetchData() {
        return __awaiter(this, void 0, void 0, function* () {
            try {
                const response = yield fetch('/api/stats');
                if (!response.ok) {
                    throw new Error(`HTTP error! status: ${response.status}`);
                }
                const data = yield response.json();
                this.updateUI(data);
            }
            catch (error) {
                console.warn('Failed to fetch stats:', error);
            }
        });
    }
    startPolling() {
        this.fetchData(); // Первый запрос сразу при старте
        this.pollInterval = window.setInterval(() => this.fetchData(), 1000);
    }
    updateUI(data) {
        // 1. Круговой индикатор CPU
        const cpuPercent = Math.min(100, Math.max(0, data.cpu.total));
        const gauge = document.getElementById('cpu-gauge');
        const valueText = document.getElementById('cpu-value');
        if (gauge && valueText) {
            gauge.style.background = `conic-gradient(var(--accent-cpu) ${cpuPercent * 3.6}deg, #444 0deg)`;
            valueText.textContent = `${cpuPercent.toFixed(1)}%`;
        }
        // 2. График истории CPU
        this.cpuHistory.push(cpuPercent);
        if (this.cpuHistory.length > this.historyLength) {
            this.cpuHistory.shift();
        }
        if (this.cpuChart) {
            this.cpuChart.data.datasets[0].data = [...this.cpuHistory];
            this.cpuChart.update('none'); // 'none' отключает анимацию для мгновенного рендера
        }
        // 3. Индикатор памяти
        const memPercent = Math.min(100, Math.max(0, data.mem.percent));
        const memBar = document.getElementById('mem-bar');
        const memUsed = document.getElementById('mem-used');
        const memTotal = document.getElementById('mem-total');
        if (memBar)
            memBar.style.width = `${memPercent}%`;
        if (memUsed)
            memUsed.textContent = (data.mem.used / 1024).toFixed(0);
        if (memTotal)
            memTotal.textContent = (data.mem.total / 1024).toFixed(0);
        // 4. Таблица процессов
        const tbody = document.getElementById('proc-list');
        if (tbody) {
            tbody.innerHTML = '';
            data.processes.forEach(proc => {
                const row = tbody.insertRow();
                row.innerHTML = `
                    <td>${proc.pid}</td>
                    <td>${proc.name}</td>
                    <td>${proc.cpu.toFixed(1)}%</td>
                    <td>${proc.mem}</td>
                `;
            });
        }
    }
    destroy() {
        if (this.pollInterval !== null) {
            window.clearInterval(this.pollInterval);
        }
        if (this.cpuChart) {
            this.cpuChart.destroy();
        }
    }
}
// Запуск после полной загрузки DOM
document.addEventListener('DOMContentLoaded', () => {
    new MonitorApp();
});
