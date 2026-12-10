// Lengan robot EtherArm - ESP32, 4 servo
// library: ESP32Servo, ESPAsyncWebServer, AsyncTCP

#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ESP32Servo.h>
#include "gambar.h"   // gambar-gambar halaman web, harus satu folder dengan file ini

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

const int jumlah = 4;
enum { BASE, BAHU, SIKU, GRIPPER };
Servo servo[jumlah];

// pin servo urutannya: base, bahu, siku, gripper
const int pinServo[jumlah] = {13, 27, 26, 14};

const int jedaGerak = 10;              // ms antar langkah
// kecepatan tiap servo: derajat per langkah, makin besar makin cepat
const int kecepatan[jumlah] = {3, 3, 3, 3};   // base, bahu, siku, gripper
// bahu dan siku: tiap sekali klik geser sebesar ini, dalam derajat
const int langkahBahuSiku = 20;
const int gripperBuka = 100;           // sudut gripper terbuka (hasil tes)
const int gripperTutup = 65;          // sudut gripper mencapit (hasil tes)
const int posisiAwal[jumlah] = {90, 40, 40, gripperTutup};   // base, bahu, siku, gripper

int sekarang[jumlah] = {90, 40, 40, gripperTutup};
int tujuan[jumlah]   = {90, 40, 40, gripperTutup};

// servo yang tombolnya sedang ditahan jalan terus ke arah ini (-1, 0, 1)
volatile int arahJalan[jumlah] = {0, 0, 0, 0};
volatile unsigned long batasWaktu[jumlah] = {0, 0, 0, 0};
volatile unsigned long mulaiTekan[jumlah] = {0, 0, 0, 0};

const char* USERNAME = "faridnextpresiden";
const char* PASSWORD = "1945";

const char halaman[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
<title>EtherArm Robo</title>
<style>
:root{
  --cyan:#5ce1e6;
  --cyan-muda:#b9f1f4;
  --biru:#004aad;
  --pink:#ffd0d0;
  --abu:#c8d0d9;
  --foto:.5;               /* kapasitas foto latar, makin kecil makin gelap */
  --font:"Trebuchet MS",system-ui,sans-serif;
}
*{box-sizing:border-box;margin:0;padding:0;font-family:var(--font);-webkit-tap-highlight-color:transparent}
body{background:#dfe6ee;display:flex;justify-content:center}

.app{width:100%;max-width:480px;min-height:100vh;min-height:100dvh;position:relative;background:#000;padding-bottom:28px}
.app::before{content:"";position:absolute;inset:0;background:url(foto-latar.jpeg) center/cover;opacity:var(--foto)}
.app > *{position:relative}
section{animation:muncul .3s ease both}
@keyframes muncul{from{opacity:0;transform:translateY(8px)}to{opacity:1;transform:none}}

header{background:var(--cyan);height:62px;display:flex;align-items:center;padding:0 12px}
header img{height:36px}
.logo-teks{color:#0a1a6e;font-size:20px}

.hero{height:min(72vw,340px);position:relative}
.lingkaran{
  position:absolute;top:16px;right:-10%;width:66%;aspect-ratio:1;border-radius:50%;overflow:hidden;
  background:linear-gradient(#bfe9ff,#e8f7ff);box-shadow:0 6px 18px #0003;
}
.lingkaran img{width:100%;height:100%;object-fit:cover;display:block}

.kartu{width:88%;margin:0 auto;background:#fff;border-radius:32px;padding:10px 16px 22px;box-shadow:0 8px 24px #0003}
.welcome{display:block;margin:0 auto;height:64px;max-width:100%}
.welcome-teks{text-align:center;font:400 44px "Brush Script MT","Segoe Script",cursive;letter-spacing:.2em}

.menu{display:grid;grid-template-columns:repeat(3,1fr);gap:12px;margin-top:6px}
.menu button{background:none;border:0;cursor:pointer}
.kotak{
  aspect-ratio:1;background:var(--cyan-muda);border-radius:26px;padding:8%;
  box-shadow:4px 5px 9px #0003;transition:transform .15s ease,box-shadow .15s ease;
}
.kotak img{width:100%;height:100%;object-fit:contain}
.menu button:active .kotak{transform:scale(.94);box-shadow:1px 2px 4px #0003}
.label,.form label{
  display:block;font-weight:800;font-style:italic;letter-spacing:.14em;padding-left:.14em;
  font-size:15px;text-align:center;
}
.label{margin-top:8px}

.panel{background:var(--pink);border-radius:30px;padding:22px 20px;margin-top:20px}
.form{background:var(--abu);border-radius:28px;padding:18px 20px 20px}
.form label{margin-top:6px}
.form input{
  width:100%;height:42px;border:0;border-radius:999px;background:#f4f4f4;
  padding:0 18px;margin:6px 0 4px;font-size:16px;outline:none;transition:box-shadow .2s;
}
.form input:focus{box-shadow:0 0 0 3px #5ce1e68a}
.tombol{
  display:block;margin:14px auto 0;height:44px;padding:0 22px 0 calc(22px + .14em);border:0;border-radius:12px;
  background:var(--biru);color:#fff;font-weight:800;font-style:italic;letter-spacing:.14em;
  font-size:16px;cursor:pointer;transition:transform .15s ease;
}
.tombol:active{transform:scale(.96)}
#pesan{text-align:center;color:#b00020;font-size:13px;font-weight:700;min-height:16px;margin-top:6px}

.halaman{display:none}
.halaman .kartu{margin-top:22px;padding:22px 20px 26px}
.halaman h2{color:var(--biru);font-size:24px;margin-bottom:12px;text-align:center}
.halaman p,.halaman li{font-size:15px;line-height:1.65;margin-bottom:8px}
.halaman ol{padding-left:22px}
.kembali{background:var(--cyan);color:#06383a;margin:0 0 14px;height:38px}

.orang{display:flex;align-items:center;gap:14px;margin:12px 0}
.foto{width:64px;height:64px;border-radius:50%;background:var(--cyan-muda);overflow:hidden;flex:none}
.foto img{width:100%;height:100%;object-fit:cover}
.orang b{display:block;font-size:16px}
.orang span{font-size:13px;color:#444}

.grup{margin:16px 0}
.grup .judul{font-weight:800;font-size:15px;margin-bottom:8px}
.baris{display:flex;gap:10px}
.baris button{
  flex:1;height:54px;border:0;border-radius:16px;background:var(--cyan-muda);font-size:15px;font-weight:800;
  box-shadow:3px 4px 7px #0003;cursor:pointer;user-select:none;-webkit-touch-callout:none;
  transition:transform .12s ease,box-shadow .12s ease;
}
.baris button:active{transform:scale(.95);box-shadow:1px 1px 3px #0003}
.baris .reset{background:var(--pink)}
</style>
</head>
<body>
<div class="app">

  <header>
    <img src="logo.webp" alt="Etherarm Robo" onerror="this.outerHTML='<b class=logo-teks>Etherarm Robo</b>'">
  </header>

  <section id="home">
    <div class="hero">
      <div class="lingkaran"><img src="lengan-robot.jpeg" alt="" onerror="this.style.display='none'"></div>
    </div>

    <div class="kartu">
      <h1 class="welcome-teks">Welcome</h1>

      <div class="menu">
        <button onclick="buka('author')">
          <div class="kotak"><img src="ikon-author.webp" alt="" onerror="this.style.visibility='hidden'"></div>
          <span class="label">Author</span>
        </button>
        <button onclick="buka('tentang')">
          <div class="kotak"><img src="ikon-tentang.webp" alt="" onerror="this.style.visibility='hidden'"></div>
          <span class="label">Tentang</span>
        </button>
        <button onclick="buka('panduan')">
          <div class="kotak"><img src="ikon-panduan.webp" alt="" onerror="this.style.visibility='hidden'"></div>
          <span class="label">Panduan</span>
        </button>
      </div>

      <div class="panel">
        <div class="form">
          <label for="u">Username</label>
          <input id="u" autocomplete="username" autocapitalize="none">
          <label for="p">Password</label>
          <input id="p" type="password" autocomplete="current-password">
          <button class="tombol" onclick="login()">Sign In</button>
          <div id="pesan"></div>
        </div>
      </div>
    </div>
  </section>

  <section class="halaman" id="tentang">
    <div class="kartu">
      <button class="tombol kembali" onclick="buka('home')">&larr; Kembali</button>
      <h2>Tentang Robot</h2>
      <p>EtherArm Robo adalah lengan robot mini berbasis ESP32 yang dikendalikan lewat halaman web.</p>
      <p>Isi bagian ini dengan jumlah servo, fungsi tiap sendi, dan kegunaan robotnya.</p>
    </div>
  </section>

  <section class="halaman" id="author">
    <div class="kartu">
      <button class="tombol kembali" onclick="buka('home')">&larr; Kembali</button>
      <h2>Author</h2>
      <div class="orang">
        <div class="foto"><img src="foto-1.webp" alt="" onerror="this.style.visibility='hidden'"></div>
        <div><b>Farid Wicaksono Anum</b><span>26/588588/SV/29486</span></div>
      </div>
      <div class="orang">
        <div class="foto"><img src="foto-2.webp" alt="" onerror="this.style.visibility='hidden'"></div>
        <div><b>Rizqi Hanif Taufiqurrahman</b><span>26/586667/SV/29093</span></div>
      </div>
      <div class="orang">
        <div class="foto"><img src="foto-3.webp" alt="" onerror="this.style.visibility='hidden'"></div>
        <div><b>Arpriando Alif Maulidan</b><span>26/583806/SV/28572</span></div>
      </div>
    </div>
  </section>

  <section class="halaman" id="panduan">
    <div class="kartu">
      <button class="tombol kembali" onclick="buka('home')">&larr; Kembali</button>
      <h2>Panduan Pengoperasian</h2>
      <ol>
        <li>Nyalakan catu daya servo dan ESP32.</li>
        <li>Sambungkan HP atau laptop ke WiFi ESP32.</li>
        <li>Buka alamat web lengan robot di browser.</li>
        <li>Masukkan username dan password, lalu tekan Sign In.</li>
        <li>Tekan tombol arah untuk menggerakkan basis, bahu, siku, dan gripper.</li>
        <li>Tekan Reset untuk mengembalikan lengan ke posisi awal.</li>
        <li>Matikan daya setelah selesai.</li>
      </ol>
    </div>
  </section>

  <section class="halaman" id="kontrol">
    <div class="kartu">
      <button class="tombol kembali" onclick="buka('home')">Sign Out</button>
      <h2>Kontrol Lengan Robot</h2>

      <div class="grup">
        <div class="judul">Basis</div>
        <div class="baris">
          <button data-servo="base" data-arah="kiri">&larr; Kiri</button>
          <button data-servo="base" data-arah="kanan">Kanan &rarr;</button>
        </div>
      </div>
      <div class="grup">
        <div class="judul">Bahu</div>
        <div class="baris">
          <button data-servo="bahu" data-arah="kiri">&larr; Kiri</button>
          <button data-servo="bahu" data-arah="kanan">Kanan &rarr;</button>
        </div>
      </div>
      <div class="grup">
        <div class="judul">Siku</div>
        <div class="baris">
          <button data-servo="siku" data-arah="naik">&uarr; Naik</button>
          <button data-servo="siku" data-arah="turun">Turun &darr;</button>
        </div>
      </div>
      <div class="grup">
        <div class="judul">Gripper</div>
        <div class="baris">
          <button data-servo="gripper" data-arah="buka">Buka</button>
          <button data-servo="gripper" data-arah="tutup">Tutup</button>
        </div>
      </div>
      <div class="grup">
        <div class="baris"><button class="reset" data-servo="reset" data-arah="">Reset Posisi</button></div>
      </div>
    </div>
  </section>

</div>

<script>
// true = login dicek di sini saja (buat tes di laptop), false = dicek esp32
const modeDemo = false;

const semua = ['home', 'tentang', 'author', 'panduan', 'kontrol'];

function buka(id) {
  semua.forEach(x => document.getElementById(x).style.display = 'none');
  document.getElementById(id).style.display = 'block';
  document.getElementById('pesan').textContent = '';
  window.scrollTo(0, 0);
}
buka('home');

async function login() {
  const u = document.getElementById('u').value.trim();
  const p = document.getElementById('p').value;
  const pesan = document.getElementById('pesan');

  if (!u || !p) {
    pesan.textContent = 'Isi username dan password dulu';
    return;
  }
  if (modeDemo) {
    if (u === 'faridnextpresiden' && p === '1945') buka('kontrol');
    else pesan.textContent = 'Username atau password salah';
    return;
  }
  try {
    const r = await fetch(`/login?u=${encodeURIComponent(u)}&p=${encodeURIComponent(p)}`);
    if (r.ok) buka('kontrol');
    else pesan.textContent = 'Username atau password salah';
  } catch (e) {
    pesan.textContent = 'Tidak terhubung ke ESP32';
  }
}

// perintah dikirim lewat websocket (cepat), kalau putus pakai alamat biasa
let ws;
function sambung() {
  ws = new WebSocket(`ws://${location.host}/ws`);
  ws.onclose = () => setTimeout(sambung, 1000);
}
if (!modeDemo) sambung();

function kirim(servo, arah) {
  if (modeDemo) return console.log(servo, arah);
  if (ws && ws.readyState === 1) {
    ws.send(`${servo},${arah}`);
    return;
  }
  const url = servo === 'reset' ? '/reset'
            : servo === 'berhenti' ? '/berhenti'
            : `/gerak?servo=${servo}&arah=${arah}`;
  fetch(url).catch(() => {});
}

// tombol ditahan = servo jalan terus, dilepas = berhenti
let ulang = null;
function berhenti() {
  if (!ulang) return;
  clearInterval(ulang);
  ulang = null;
  kirim('berhenti', '');
}
document.querySelectorAll('[data-servo]').forEach(b => {
  const { servo, arah } = b.dataset;
  b.addEventListener('pointerdown', () => {
    kirim(servo, arah);
    // cuma basis yang jalan terus selama ditahan, yang lain sekali klik
    if (servo === 'base') ulang = setInterval(() => kirim(servo, arah), 100);
  });
  ['pointerup', 'pointerleave', 'pointercancel'].forEach(e =>
    b.addEventListener(e, berhenti));
  b.addEventListener('contextmenu', e => e.preventDefault());
});
</script>
</body>
</html>

)rawliteral";

// semua perintah (dari websocket maupun alamat biasa) lewat sini
// contoh: perintah("base", "kiri"), perintah("reset", ""), perintah("berhenti", "")
void perintah(const String &s, const String &a) {
  if (s == "berhenti") {
    for (int i = 0; i < jumlah; i++) {
      // ditahan lama = berhenti di posisi sekarang, cuma ketukan = lompatannya diselesaikan
      if (arahJalan[i] != 0 && millis() - mulaiTekan[i] > 250) tujuan[i] = sekarang[i];
      arahJalan[i] = 0;
    }
    return;
  }
  if (s == "reset") {
    for (int i = 0; i < jumlah; i++) {
      arahJalan[i] = 0;
      tujuan[i] = posisiAwal[i];
    }
    return;
  }

  if (s == "base") {
    // basis jalan terus selama tombol ditahan
    int arah = (a == "kanan") ? 1 : -1;
    if (arahJalan[BASE] == 0) mulaiTekan[BASE] = millis();
    arahJalan[BASE] = arah;
    batasWaktu[BASE] = millis() + 400;   // berhenti sendiri kalau 400 ms tidak ada kiriman
  } else if (s == "bahu") {
    int arah = (a == "kanan") ? 1 : -1;
    tujuan[BAHU] = constrain(tujuan[BAHU] + arah * langkahBahuSiku, 0, 180);
  } else if (s == "siku") {
    int arah = (a == "naik") ? 1 : -1;
    tujuan[SIKU] = constrain(tujuan[SIKU] + arah * langkahBahuSiku, 0, 180);
  } else if (s == "gripper") {
    tujuan[GRIPPER] = (a == "buka") ? gripperBuka : gripperTutup;
  }
}

void saatWebsocket(AsyncWebSocket *srv, AsyncWebSocketClient *klien,
                   AwsEventType tipe, void *arg, uint8_t *data, size_t len) {
  if (tipe == WS_EVT_DATA) {
    AwsFrameInfo *info = (AwsFrameInfo *)arg;
    if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
      String pesan;
      pesan.concat((char *)data, len);
      int koma = pesan.indexOf(',');
      if (koma < 0) return;
      perintah(pesan.substring(0, koma), pesan.substring(koma + 1));
    }
  } else if (tipe == WS_EVT_DISCONNECT) {
    for (int i = 0; i < jumlah; i++) arahJalan[i] = 0;   // koneksi putus, servo berhenti
  }
}

// kirim gambar dari flash, disimpan di browser 1 hari
void kirimGambar(AsyncWebServerRequest *r, const char *tipe, const uint8_t *data, size_t panjang) {
  AsyncWebServerResponse *res = r->beginResponse_P(200, tipe, data, panjang);
  res->addHeader("Cache-Control", "max-age=86400");
  r->send(res);
}

void setup() {
  Serial.begin(115200);

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  // servo dinyalakan satu per satu supaya arusnya tidak menyentak
  for (int i = 0; i < jumlah; i++) {
    servo[i].setPeriodHertz(50);
    servo[i].attach(pinServo[i], 500, 2400);
    sekarang[i] = tujuan[i] = posisiAwal[i];
    servo[i].write(posisiAwal[i]);
    delay(300);
  }

  WiFi.softAP("EtherarmRobo", "12345678");
  WiFi.setSleep(false);               // WiFi tidak tidur, jadi respon lebih cepat
  Serial.print("alamat: ");
  Serial.println(WiFi.softAPIP());

  ws.onEvent(saatWebsocket);
  server.addHandler(&ws);

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *r) {
    r->send_P(200, "text/html", halaman);
  });

  server.on("/foto-latar.jpeg", HTTP_GET, [](AsyncWebServerRequest *r) {
    kirimGambar(r, "image/jpeg", gbLatar, sizeof(gbLatar));
  });
  server.on("/lengan-robot.jpeg", HTTP_GET, [](AsyncWebServerRequest *r) {
    kirimGambar(r, "image/jpeg", gbLengan, sizeof(gbLengan));
  });
  server.on("/logo.webp", HTTP_GET, [](AsyncWebServerRequest *r) {
    kirimGambar(r, "image/webp", gbLogo, sizeof(gbLogo));
  });
  server.on("/ikon-author.webp", HTTP_GET, [](AsyncWebServerRequest *r) {
    kirimGambar(r, "image/webp", gbAuthor, sizeof(gbAuthor));
  });
  server.on("/ikon-tentang.webp", HTTP_GET, [](AsyncWebServerRequest *r) {
    kirimGambar(r, "image/webp", gbTentang, sizeof(gbTentang));
  });
  server.on("/ikon-panduan.webp", HTTP_GET, [](AsyncWebServerRequest *r) {
    kirimGambar(r, "image/webp", gbPanduan, sizeof(gbPanduan));
  });
  server.on("/foto-1.webp", HTTP_GET, [](AsyncWebServerRequest *r) {
    kirimGambar(r, "image/webp", gbFoto1, sizeof(gbFoto1));
  });
  server.on("/foto-2.webp", HTTP_GET, [](AsyncWebServerRequest *r) {
    kirimGambar(r, "image/webp", gbFoto2, sizeof(gbFoto2));
  });
  server.on("/foto-3.webp", HTTP_GET, [](AsyncWebServerRequest *r) {
    kirimGambar(r, "image/webp", gbFoto3, sizeof(gbFoto3));
  });

  server.on("/login", HTTP_GET, [](AsyncWebServerRequest *r) {
    if (r->hasParam("u") && r->hasParam("p") &&
        r->getParam("u")->value() == USERNAME &&
        r->getParam("p")->value() == PASSWORD) {
      r->send(200, "text/plain", "ok");
    } else {
      r->send(401, "text/plain", "gagal");
    }
  });

  // alamat biasa tetap ada buat tes di browser, contoh: /gerak?servo=base&arah=kiri
  server.on("/gerak", HTTP_GET, [](AsyncWebServerRequest *r) {
    if (!r->hasParam("servo") || !r->hasParam("arah")) {
      r->send(400, "text/plain", "parameter kurang");
      return;
    }
    perintah(r->getParam("servo")->value(), r->getParam("arah")->value());
    r->send(200, "text/plain", "ok");
  });

  server.on("/berhenti", HTTP_GET, [](AsyncWebServerRequest *r) {
    perintah("berhenti", "");
    r->send(200, "text/plain", "ok");
  });

  server.on("/reset", HTTP_GET, [](AsyncWebServerRequest *r) {
    perintah("reset", "");
    r->send(200, "text/plain", "ok");
  });

  server.begin();
}

void loop() {
  static unsigned long terakhirBersih = 0;
  if (millis() - terakhirBersih > 1000) {
    terakhirBersih = millis();
    ws.cleanupClients();
  }

  static unsigned long terakhir = 0;
  if (millis() - terakhir < jedaGerak) return;
  terakhir = millis();

  for (int i = 0; i < jumlah; i++) {
    if (arahJalan[i] != 0) {
      if (millis() > batasWaktu[i]) arahJalan[i] = 0;
      else tujuan[i] = constrain(tujuan[i] + arahJalan[i] * kecepatan[i], 0, 180);
    }
    int selisih = tujuan[i] - sekarang[i];
    if (selisih == 0) continue;
    int gerak = min(abs(selisih), kecepatan[i]);
    sekarang[i] += (selisih > 0) ? gerak : -gerak;
    servo[i].write(sekarang[i]);
  }
}