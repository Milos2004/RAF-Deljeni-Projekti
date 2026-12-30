let poslednjiPodaci = null;

async function ucitajSenzore() {
  const dot = document.getElementById("status-dot");
  const statusText = document.getElementById("status-text");

  try {
    const res = await fetch("/device/latest");
    if (!res.ok) {
      throw new Error(`HTTP greška: ${res.status}`);
    }
    const data = await res.json();

    if (!data) {
      dot.className = "dot offline";
      statusText.textContent = "Nema podataka";
      return;
    }

    poslednjiPodaci = data;

    document.getElementById("temperature").textContent =
      data.temperature != null ? `${data.temperature.toFixed(1)} °C` : "—";
    document.getElementById("humidity").textContent =
      data.humidity != null ? `${data.humidity} %` : "—";

    const lightEl = document.getElementById("light");
    const lightIcon = document.getElementById("light-icon");
    if (data.light_val === 0) {
      lightEl.textContent = "Svetlo";
      lightIcon.className = "fa-solid fa-sun icon";
    } else if (data.light_val === 1) {
      lightEl.textContent = "Mrak";
      lightIcon.className = "fa-solid fa-moon icon";
    } else {
      lightEl.textContent = data.light_val ?? "—";
    }

    document.getElementById("mq7").textContent =
      data.mq7_val != null ? `${data.mq7_val}` : "—";

    dot.className = "dot online";
    statusText.textContent = "Online";
  } catch (err) {
    console.error("Greška pri učitavanju senzora:", err);
    dot.className = "dot offline";
    statusText.textContent = "Offline";
  }
}

ucitajSenzore();
setInterval(ucitajSenzore, 1000);

async function dohvatiPrognozu(lat, lon, nazivLokacije) {
  try {
    const url = `https://api.open-meteo.com/v1/forecast?latitude=${lat}&longitude=${lon}&current=temperature_2m,relative_humidity_2m,weather_code&daily=temperature_2m_max,temperature_2m_min&timezone=auto`;
    const res = await fetch(url);
    const data = await res.json();

    document.getElementById("weather-location").textContent = nazivLokacije;
    document.getElementById("ext-temp").textContent =
      `${data.current.temperature_2m.toFixed(1)} °C`;
    document.getElementById("ext-hum").textContent =
      `${data.current.relative_humidity_2m} %`;
    document.getElementById("ext-min").textContent =
      `${data.daily.temperature_2m_min[0].toFixed(1)} °C`;
    document.getElementById("ext-max").textContent =
      `${data.daily.temperature_2m_max[0].toFixed(1)} °C`;
  } catch (err) {
    console.error("Greška pri učitavanju prognoze:", err);
    document.getElementById("weather-location").textContent = "Greška pri učitavanju";
  }
}

function ucitajVremenskuPrognozu() {
  const beograd = { lat: 44.8176, lon: 20.4633, label: "Beograd (podrazumevano)" };

  if (!navigator.geolocation) {
    dohvatiPrognozu(beograd.lat, beograd.lon, beograd.label);
    return;
  }

  navigator.geolocation.getCurrentPosition(
    (pos) => {
      dohvatiPrognozu(
        pos.coords.latitude,
        pos.coords.longitude,
        "Vaša lokacija"
      );
    },
    () => {
      dohvatiPrognozu(beograd.lat, beograd.lon, beograd.label);
    },
    { timeout: 5000 }
  );
}

ucitajVremenskuPrognozu();

let trendChartInstance = null;

async function ucitajStatistike() {
  try {
    const res = await fetch("/stats/daily-trend");
    if (!res.ok) {
      throw new Error(`HTTP greška: ${res.status}`);
    }
    const data = await res.json();

    if (!data || data.length === 0) {
      return;
    }

    const labels = data.map(item =>
      new Date(item.bucket).toLocaleTimeString("sr-RS", { hour: "2-digit", minute: "2-digit" })
    );
    const temps = data.map(item => item.avgTemp);
    const hums = data.map(item => item.avgHumidity);
    const gases = data.map(item => item.avgMq7);

    const ctx = document.getElementById("trendChart").getContext("2d");

    if (trendChartInstance) {
      trendChartInstance.destroy();
    }

    trendChartInstance = new Chart(ctx, {
      type: "line",
      data: {
        labels: labels,
        datasets: [
          {
            label: "Temperatura (°C)",
            data: temps,
            borderColor: "#f97316",
            backgroundColor: "rgba(249, 115, 22, 0.15)",
            tension: 0.35,
            yAxisID: "y"
          },
          {
            label: "Vlažnost (%)",
            data: hums,
            borderColor: "#38bdf8",
            backgroundColor: "rgba(56, 189, 248, 0.15)",
            tension: 0.35,
            yAxisID: "y"
          },
          {
            label: "Gas (MQ-7)",
            data: gases,
            borderColor: "#a855f7",
            backgroundColor: "rgba(168, 85, 247, 0.15)",
            tension: 0.35,
            yAxisID: "y1"
          }
        ]
      },
      options: {
        responsive: true,
        maintainAspectRatio: false,
        interaction: {
          mode: "index",
          intersect: false
        },
        plugins: {
          legend: {
            labels: { color: "#e2e8f0" }
          }
        },
        scales: {
          x: {
            ticks: { color: "#94a3b8" },
            grid: { color: "rgba(148, 163, 184, 0.1)" }
          },
          y: {
            type: "linear",
            display: true,
            position: "left",
            ticks: { color: "#94a3b8" },
            grid: { color: "rgba(148, 163, 184, 0.1)" }
          },
          y1: {
            type: "linear",
            display: true,
            position: "right",
            ticks: { color: "#a855f7" },
            grid: { drawOnChartArea: false }
          }
        }
      }
    });
  } catch (err) {
    console.error("Greška pri učitavanju statistika za grafikon:", err);
  }
}

ucitajStatistike();
setInterval(ucitajStatistike, 60000);

async function pitajAi(pitanje) {
  const responseBox = document.getElementById("ai-response");
  const sendBtn = document.getElementById("ai-send");
  const input = document.getElementById("ai-input");

  responseBox.textContent = "Razmišljam...";
  sendBtn.disabled = true;

  try {
    const res = await fetch("/ai/analyze", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({
        question: pitanje,
        ...(poslednjiPodaci || {})
      })
    });

    if (!res.ok) {
      throw new Error(`HTTP greška: ${res.status}`);
    }

    const data = await res.json();
    console.log("AI JSON odgovor:", data);

    responseBox.textContent =
      data.odgovor ??
      data.answer ??
      data.choices?.[0]?.message?.content ??
      "Nema odgovora.";
    input.value = "";
  } catch (err) {
    console.error("Greška pri komunikaciji sa AI:", err);
    responseBox.textContent = "Greška pri dobijanju odgovora od servera.";
  } finally {
    sendBtn.disabled = false;
  }
}

document.getElementById("ai-form").addEventListener("submit", (e) => {
  e.preventDefault();
  const pitanje = document.getElementById("ai-input").value.trim();
  if (pitanje) {
    pitajAi(pitanje);
  }
});