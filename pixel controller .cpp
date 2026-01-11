#include <ESP8266WiFi.h>
#include <DNSServer.h>
#include <ESP8266WebServer.h>
#include <Adafruit_NeoPixel.h>
#include <math.h>

// Add missing sin8 function implementation
uint8_t sin8(uint8_t theta) {
  return (uint8_t)(sin(theta * TWO_PI / 255.0) * 127.5 + 127.5);
}

uint8_t cos8(uint8_t theta) {
  return (uint8_t)(cos(theta * TWO_PI / 255.0) * 127.5 + 127.5);
}

// WiFi Configuration
const char *ssid = "RGB_Matrix_AP";
const char *password = "password123";
const byte DNS_PORT = 53;

// LED Configuration
const int LED_PIN = 5;      // D1 on NodeMCU (GPIO5)
const int NUM_LEDS = 16;    // 4x4 matrix = 16 LEDs

// Network Configuration
IPAddress apIP(192, 168, 4, 1);
IPAddress gateway(192, 168, 4, 1);
IPAddress subnet(255, 255, 255, 0);

// Create server objects
DNSServer dnsServer;
ESP8266WebServer webServer(80);

// Initialize NeoPixel strip
Adafruit_NeoPixel strip = Adafruit_NeoPixel(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// Store your HTML page - FIXED VERSION WITH 85 EFFECTS (60+20+5)
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>LED Controller</title>
    <style>
        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
        }
        
        body {
            background-color: #FFF9E6;
            color: #333;
            height: 100vh;
            overflow: hidden;
            position: relative;
            padding: 20px;
        }
        
        .header {
            display: flex;
            justify-content: space-between;
            align-items: center;
            margin-bottom: 30px;
        }
        
        .top-btn {
            width: 40px;
            height: 40px;
            border-radius: 50%;
            background-color: #87CEEB;
            border: none;
            color: white;
            font-size: 18px;
            font-weight: bold;
            cursor: pointer;
            display: flex;
            align-items: center;
            justify-content: center;
            box-shadow: 0 4px 8px rgba(0,0,0,0.1);
            transition: all 0.3s ease;
        }
        
        .top-btn:hover {
            transform: scale(1.1);
            box-shadow: 0 6px 12px rgba(0,0,0,0.15);
        }
        
        .top-btn:active {
            transform: scale(0.95);
        }
        
        .color-picker-container {
            display: flex;
            justify-content: center;
            margin-bottom: 30px;
        }
        
        .color-picker {
            width: 500px;
            height: 500px;
            border-radius: 50%;
            background: conic-gradient(red, yellow, lime, aqua, blue, magenta, red);
            position: relative;
            box-shadow: 0 8px 25px rgba(0,0,0,0.15);
            border: 8px solid white;
            cursor: pointer;
        }
        
        .color-selector {
            width: 35px;
            height: 35px;
            border-radius: 50%;
            background-color: white;
            border: 4px solid #333;
            position: absolute;
            top: 50%;
            left: 50%;
            transform: translate(-50%, -50%);
            pointer-events: none;
            box-shadow: 0 2px 6px rgba(0,0,0,0.3);
        }
        
        .brightness-control {
            margin: 30px 0;
            padding: 0 20px;
        }
        
        .slider-label {
            display: flex;
            justify-content: space-between;
            margin-bottom: 15px;
            font-size: 18px;
            font-weight: 600;
            color: #555;
        }
        
        .slider {
            width: 100%;
            height: 12px;
            -webkit-appearance: none;
            background: linear-gradient(to right, #000, #fff);
            border-radius: 10px;
            outline: none;
            box-shadow: 0 2px 6px rgba(0,0,0,0.1);
        }
        
        .slider::-webkit-slider-thumb {
            -webkit-appearance: none;
            width: 28px;
            height: 28px;
            border-radius: 50%;
            background: #87CEEB;
            border: 3px solid white;
            cursor: pointer;
            box-shadow: 0 2px 6px rgba(0,0,0,0.2);
            transition: all 0.2s ease;
        }
        
        .slider::-webkit-slider-thumb:hover {
            transform: scale(1.1);
            background: #5F9EA0;
        }
        
        .preset-section {
            margin: 25px 0;
            padding: 0 20px;
        }
        
        .section-label {
            font-size: 16px;
            font-weight: 600;
            margin-bottom: 15px;
            color: #666;
            text-align: center;
        }
        
        .preset-colors {
            display: grid;
            grid-template-columns: repeat(6, 1fr);
            gap: 15px;
            margin-bottom: 20px;
        }
        
        .color-btn {
            width: 50px;
            height: 50px;
            border-radius: 50%;
            border: none;
            cursor: pointer;
            box-shadow: 0 4px 8px rgba(0,0,0,0.15);
            transition: all 0.3s ease;
            margin: 0 auto;
        }
        
        .color-btn:hover {
            transform: scale(1.15);
            box-shadow: 0 6px 12px rgba(0,0,0,0.2);
        }
        
        .color-btn:active {
            transform: scale(0.95);
        }
        
        .white-picker-overlay {
            position: absolute;
            top: 0;
            left: 0;
            width: 100%;
            height: 100%;
            background-color: #FFF9E6;
            z-index: 10;
            display: none;
            flex-direction: column;
            align-items: center;
            justify-content: center;
            padding: 40px;
        }
        
        .white-picker-title {
            font-size: 28px;
            margin-bottom: 40px;
            color: #333;
            font-weight: 600;
        }
        
        .white-options {
            display: flex;
            flex-direction: column;
            gap: 25px;
            width: 100%;
            max-width: 350px;
        }
        
        .white-option {
            display: flex;
            align-items: center;
            gap: 20px;
            padding: 20px;
            border-radius: 20px;
            background-color: white;
            box-shadow: 0 6px 15px rgba(0,0,0,0.1);
            cursor: pointer;
            transition: all 0.3s ease;
        }
        
        .white-option:hover {
            transform: translateY(-5px);
            box-shadow: 0 10px 20px rgba(0,0,0,0.15);
        }
        
        .white-color {
            width: 60px;
            height: 60px;
            border-radius: 15px;
        }
        
        .warm-white {
            background: linear-gradient(135deg, #FFE4B5, #F5DEB3);
        }
        
        .cool-white {
            background: linear-gradient(135deg, #F5F5F5, #E6E6FA);
        }
        
        .white-label {
            font-size: 20px;
            font-weight: bold;
            color: #333;
        }
        
        .back-btn {
            position: absolute;
            top: 30px;
            right: 30px;
            padding: 12px 25px;
            background-color: #87CEEB;
            color: white;
            border: none;
            border-radius: 25px;
            cursor: pointer;
            font-size: 16px;
            font-weight: 600;
            box-shadow: 0 4px 8px rgba(0,0,0,0.15);
            transition: all 0.3s ease;
        }
        
        .back-btn:hover {
            background-color: #5F9EA0;
            transform: scale(1.05);
        }
        
        .effects-panel {
            position: fixed;
            top: 0;
            left: -100%;
            width: 80%;
            height: 100%;
            background-color: white;
            box-shadow: 4px 0 20px rgba(0,0,0,0.2);
            z-index: 5;
            transition: left 0.4s cubic-bezier(0.25, 0.46, 0.45, 0.94);
            padding: 30px 20px;
            overflow-y: auto;
        }
        
        .effects-panel.open {
            left: 0;
        }
        
        .effects-title {
            font-size: 24px;
            margin-bottom: 25px;
            text-align: center;
            color: #333;
            font-weight: 600;
        }
        
        .effects-grid {
            display: grid;
            grid-template-columns: repeat(2, 1fr);
            gap: 12px;
        }
        
        .effect-btn {
            padding: 16px 8px;
            background-color: #f8f8f8;
            border: none;
            border-radius: 15px;
            cursor: pointer;
            font-size: 13px;
            text-align: center;
            transition: all 0.2s ease;
            color: #555;
            font-weight: 500;
            box-shadow: 0 2px 6px rgba(0,0,0,0.08);
        }
        
        .effect-btn:hover {
            background-color: #e8e8e8;
            transform: translateY(-2px);
            box-shadow: 0 4px 10px rgba(0,0,0,0.12);
        }
        
        .effect-btn.active {
            background-color: #87CEEB;
            color: white;
            box-shadow: 0 4px 12px rgba(135, 206, 235, 0.4);
        }
        
        .white-effect-btn {
            padding: 16px 8px;
            background-color: #f0f8ff;
            border: none;
            border-radius: 15px;
            cursor: pointer;
            font-size: 13px;
            text-align: center;
            transition: all 0.2s ease;
            color: #4682B4;
            font-weight: 500;
            box-shadow: 0 2px 6px rgba(0,0,0,0.08);
            border: 2px solid #87CEEB;
        }
        
        .white-effect-btn:hover {
            background-color: #e0f0ff;
            transform: translateY(-2px);
            box-shadow: 0 4px 10px rgba(0,0,0,0.12);
        }
        
        .white-effect-btn.active {
            background-color: #4682B4;
            color: white;
            box-shadow: 0 4px 12px rgba(70, 130, 180, 0.4);
        }
        
        .swipe-indicator {
            position: absolute;
            top: 50%;
            right: 15px;
            transform: translateY(-50%);
            width: 6px;
            height: 50px;
            background-color: #ddd;
            border-radius: 3px;
        }
        
        .close-effects-btn {
            position: absolute;
            top: 20px;
            left: 20px;
            width: 30px;
            height: 30px;
            border-radius: 50%;
            background-color: #ff6b6b;
            color: white;
            border: none;
            font-size: 18px;
            cursor: pointer;
            display: flex;
            align-items: center;
            justify-content: center;
            z-index: 6;
        }
        
        .effects-section-title {
            font-size: 18px;
            font-weight: 600;
            margin: 20px 0 10px 0;
            color: #666;
            text-align: center;
            padding-bottom: 5px;
            border-bottom: 2px solid #87CEEB;
        }
        
        @media (max-width: 600px) {
            .color-picker {
                width: 350px;
                height: 350px;
            }
            
            .preset-colors {
                grid-template-columns: repeat(3, 1fr);
                gap: 12px;
            }
            
            .color-btn {
                width: 45px;
                height: 45px;
            }
            
            .effects-grid {
                grid-template-columns: 1fr;
            }
        }
        
        /* Mobile optimization for touch */
        @media (hover: none) {
            .effect-btn:active {
                background-color: #87CEEB;
                color: white;
            }
            
            .color-btn:active {
                transform: scale(0.95);
            }
        }
    </style>
</head>
<body>
    <div class="header">
        <button class="top-btn" id="colorPickerBtn" title="White Picker">W</button>
        <button class="top-btn" id="toggleBtn" title="Power">⚡</button>
    </div>
    
    <div class="color-picker-container">
        <div class="color-picker" id="colorPicker">
            <div class="color-selector"></div>
        </div>
    </div>
    
    <div class="brightness-control">
        <div class="slider-label">
            <span>Brightness</span>
            <span id="brightnessValue">50%</span>
        </div>
        <input type="range" min="0" max="100" value="50" class="slider" id="brightnessSlider">
    </div>
    
    <div class="preset-section">
        <div class="section-label">Preset</div>
        <div class="preset-colors">
            <button class="color-btn" style="background-color: #FF5252;"></button>
            <button class="color-btn" style="background-color: #FF9800;"></button>
            <button class="color-btn" style="background-color: #FFEB3B;"></button>
            <button class="color-btn" style="background-color: #4CAF50;"></button>
            <button class="color-btn" style="background-color: #2196F3;"></button>
            <button class="color-btn" style="background-color: #9C27B0;"></button>
        </div>
    </div>
    
    <div class="preset-section">
        <div class="section-label">Classic</div>
        <div class="preset-colors">
            <button class="color-btn" style="background-color: #E91E63;"></button>
            <button class="color-btn" style="background-color: #FF5722;"></button>
            <button class="color-btn" style="background-color: #CDDC39;"></button>
            <button class="color-btn" style="background-color: #00BCD4;"></button>
            <button class="color-btn" style="background-color: #3F51B5;"></button>
            <button class="color-btn" style="background-color: #673AB7;"></button>
        </div>
    </div>
    
    <div class="white-picker-overlay" id="whitePickerOverlay">
        <div class="white-picker-title">Select White Temperature</div>
        <div class="white-options">
            <div class="white-option" id="warmWhite">
                <div class="white-color warm-white"></div>
                <div class="white-label">Warm White</div>
            </div>
            <div class="white-option" id="coolWhite">
                <div class="white-color cool-white"></div>
                <div class="white-label">Cool White</div>
            </div>
        </div>
        <button class="back-btn" id="backFromWhite">Back</button>
    </div>
    
    <div class="effects-panel" id="effectsPanel">
        <button class="close-effects-btn" id="closeEffectsBtn">✕</button>
        <div class="effects-title">LED Effects</div>
        
        <div class="effects-section-title">Color Effects (1-60)</div>
        <div class="effects-grid" id="effectsGrid">
            <!-- Effects 1-60 will be added dynamically -->
        </div>
        
        <div class="effects-section-title">Additional Effects (61-80)</div>
        <div class="effects-grid" id="additionalEffectsGrid">
            <!-- Effects 61-80 will be added dynamically -->
        </div>
        
        <div class="effects-section-title">White Effects (81-85)</div>
        <div class="effects-grid" id="whiteEffectsGrid">
            <!-- White Effects 81-85 will be added dynamically -->
        </div>
    </div>

    <script>
        // DOM Elements
        const colorPickerBtn = document.getElementById('colorPickerBtn');
        const toggleBtn = document.getElementById('toggleBtn');
        const colorPicker = document.getElementById('colorPicker');
        const brightnessSlider = document.getElementById('brightnessSlider');
        const brightnessValue = document.getElementById('brightnessValue');
        const whitePickerOverlay = document.getElementById('whitePickerOverlay');
        const backFromWhite = document.getElementById('backFromWhite');
        const warmWhite = document.getElementById('warmWhite');
        const coolWhite = document.getElementById('coolWhite');
        const effectsPanel = document.getElementById('effectsPanel');
        const effectsGrid = document.getElementById('effectsGrid');
        const additionalEffectsGrid = document.getElementById('additionalEffectsGrid');
        const whiteEffectsGrid = document.getElementById('whiteEffectsGrid');
        const colorBtns = document.querySelectorAll('.color-btn');
        const closeEffectsBtn = document.getElementById('closeEffectsBtn');
        
        // State
        let isOn = true;
        let isDragging = false;
        let isEffectsOpen = false;
        let startX = 0;
        let currentX = 0;
        let isColorPickerDragging = false;
        
        // Effects list for 1-60
        const effects = [
            "Solid Color", "Rainbow", "Rainbow Cycle", "Color Wipe", "Theater Chase", 
            "Blink", "Running Lights", "Meteor", "Twinkle", "Cycling Wipe",
            "Fire", "Confetti", "Police", "BPM", "Strobe",
            "Waves", "Comet", "Checkerboard", "Split Color", "Rainbow Fast",
            "Reverse Wipe", "Theater Rainbow", "Twinkle Random", "Pulse", "Sparkle",
            "Bounce", "Fade In Out", "Dual Chase", "Rainbow Wave", "Meteor Rainbow",
            "Breath", "Spiral", "Random Flash", "Alternate", "Color Chase",
            "Double Comet", "Rainbow Bounce", "Pulse Rainbow", "Dense Sparkle", "Dual Wave",
            "Chase Rainbow", "Dense Twinkle", "Moving Blocks", "Rainbow Spiral", "Comet Rainbow",
            "Fast Pulse", "Sparkle Rainbow", "Alternate Rainbow", "Slow Wave", "Triple Chase",
            "Bright Twinkle", "Rainbow Pulse", "Moving Dots", "Multi Sparkle", "Wave Rainbow",
            "Chase Blocks", "Rainbow Sparkle", "Alternate Blocks", "Dual Comet", "Slow Pulse"
        ];
        
        // Additional effects list for 61-80
        const additionalEffects = [
            "Music Visualizer", "Rainbow Fire", "Color Dance", "Matrix Rain", "Galaxy Spin",
            "Energy Pulse", "Water Ripple", "Heart Beat", "Christmas Lights", "Fireworks",
            "Plasma Ball", "Lava Lamp", "Aurora Borealis", "Ocean Waves", "Desert Sunset",
            "Northern Lights", "Rainbow Tornado", "Color Tornado", "Sparkle Storm", "Rainbow Explosion"
        ];
        
        // White effects list for 81-85
        const whiteEffects = [
            "Warm Glow", "Cool Pulse", "White Strobe", "Soft Fade", "Candle Light"
        ];
        
        // Initialize effects grid 1-60
        effects.forEach((effect, index) => {
            const effectBtn = document.createElement('button');
            effectBtn.className = 'effect-btn';
            effectBtn.textContent = effect;
            effectBtn.dataset.id = index;
            effectBtn.onclick = () => setEffect(index);
            effectsGrid.appendChild(effectBtn);
        });
        
        // Initialize additional effects grid 61-80
        additionalEffects.forEach((effect, index) => {
            const effectBtn = document.createElement('button');
            effectBtn.className = 'effect-btn';
            effectBtn.textContent = effect;
            effectBtn.dataset.id = index + 60; // Start from 61
            effectBtn.onclick = () => setEffect(index + 60);
            additionalEffectsGrid.appendChild(effectBtn);
        });
        
        // Initialize white effects grid 81-85
        whiteEffects.forEach((effect, index) => {
            const effectBtn = document.createElement('button');
            effectBtn.className = 'white-effect-btn';
            effectBtn.textContent = effect;
            effectBtn.dataset.id = index + 80; // Start from 81
            effectBtn.onclick = () => setEffect(index + 80);
            whiteEffectsGrid.appendChild(effectBtn);
        });
        
        // Initialize with first effect active
        document.querySelector('.effect-btn[data-id="0"]').classList.add('active');
        
        // Color picker functionality
        function handleColorPickerClick(event) {
            const picker = document.getElementById('colorPicker');
            const selector = document.querySelector('.color-selector');
            const rect = picker.getBoundingClientRect();
            
            const x = event.clientX - rect.left;
            const y = event.clientY - rect.top;
            
            const centerX = rect.width / 2;
            const centerY = rect.height / 2;
            const deltaX = x - centerX;
            const deltaY = y - centerY;
            const distance = Math.sqrt(deltaX * deltaX + deltaY * deltaY);
            const radius = rect.width / 2 - 20;
            
            if (distance > radius) return;
            
            selector.style.left = x + 'px';
            selector.style.top = y + 'px';
            
            const angle = Math.atan2(deltaY, deltaX) * 180 / Math.PI;
            const normalizedAngle = (angle + 360) % 360;
            const hue = normalizedAngle;
            
            const hexColor = hslToHex(hue, 100, 50);
            setQuickColor(hexColor);
        }
        
        // Utility functions
        function hslToHex(h, s, l) {
            h /= 360;
            s /= 100;
            l /= 100;
            
            let r, g, b;
            
            if (s === 0) {
                r = g = b = l;
            } else {
                const hue2rgb = (p, q, t) => {
                    if (t < 0) t += 1;
                    if (t > 1) t -= 1;
                    if (t < 1/6) return p + (q - p) * 6 * t;
                    if (t < 1/2) return q;
                    if (t < 2/3) return p + (q - p) * (2/3 - t) * 6;
                    return p;
                };
                
                const q = l < 0.5 ? l * (1 + s) : l + s - l * s;
                const p = 2 * l - q;
                r = hue2rgb(p, q, h + 1/3);
                g = hue2rgb(p, q, h);
                b = hue2rgb(p, q, h - 1/3);
            }
            
            const toHex = x => {
                const hex = Math.round(x * 255).toString(16);
                return hex.length === 1 ? '0' + hex : hex;
            };
            
            return `#${toHex(r)}${toHex(g)}${toHex(b)}`;
        }
        
        function setQuickColor(hex) {
            fetch('/color?hex=' + hex.substring(1)).catch(err => console.log('Error:', err));
        }
        
        function setEffect(id) {
            // Remove active class from all effect buttons
            document.querySelectorAll('.effect-btn, .white-effect-btn').forEach(b => {
                b.classList.remove('active');
            });
            
            // Add active class to clicked button
            const clickedBtn = document.querySelector(`[data-id="${id}"]`);
            if (clickedBtn) {
                clickedBtn.classList.add('active');
            }
            
            fetch('/effect?id=' + id).catch(err => console.log('Error:', err));
        }
        
        function toggleEffectsPanel(open) {
            if (open) {
                effectsPanel.classList.add('open');
                isEffectsOpen = true;
            } else {
                effectsPanel.classList.remove('open');
                isEffectsOpen = false;
            }
        }
        
        // Event Listeners
        colorPickerBtn.addEventListener('click', () => {
            whitePickerOverlay.style.display = 'flex';
        });
        
        toggleBtn.addEventListener('click', () => {
            isOn = !isOn;
            toggleBtn.style.backgroundColor = isOn ? '#87CEEB' : '#FF6B6B';
            toggleBtn.innerHTML = isOn ? '⚡' : '○';
            fetch('/toggle').catch(err => console.log('Error:', err));
        });
        
        // Color picker mouse events
        colorPicker.addEventListener('mousedown', (e) => {
            isColorPickerDragging = true;
            handleColorPickerClick(e);
        });
        
        document.addEventListener('mousemove', (e) => {
            if (isColorPickerDragging) {
                handleColorPickerClick(e);
            }
        });
        
        document.addEventListener('mouseup', () => {
            isColorPickerDragging = false;
        });
        
        // Color picker touch events
        colorPicker.addEventListener('touchstart', (e) => {
            isColorPickerDragging = true;
            handleColorPickerClick(e.touches[0]);
            e.preventDefault();
        });
        
        document.addEventListener('touchmove', (e) => {
            if (isColorPickerDragging) {
                handleColorPickerClick(e.touches[0]);
                e.preventDefault();
            }
        });
        
        document.addEventListener('touchend', () => {
            isColorPickerDragging = false;
        });
        
        brightnessSlider.addEventListener('input', () => {
            const value = brightnessSlider.value;
            brightnessValue.textContent = `${value}%`;
            fetch(`/brightness?val=${Math.round(value * 2.55)}`).catch(err => console.log('Error:', err));
        });
        
        backFromWhite.addEventListener('click', () => {
            whitePickerOverlay.style.display = 'none';
        });
        
        warmWhite.addEventListener('click', () => {
            setQuickColor('#FFE4B5');
            whitePickerOverlay.style.display = 'none';
        });
        
        coolWhite.addEventListener('click', () => {
            setQuickColor('#F5F5F5');
            whitePickerOverlay.style.display = 'none';
        });
        
        colorBtns.forEach(btn => {
            btn.addEventListener('click', () => {
                const color = getComputedStyle(btn).backgroundColor;
                const rgb = color.match(/\d+/g);
                const hex = '#' + 
                    ('0' + parseInt(rgb[0]).toString(16)).slice(-2) +
                    ('0' + parseInt(rgb[1]).toString(16)).slice(-2) +
                    ('0' + parseInt(rgb[2]).toString(16)).slice(-2);
                setQuickColor(hex);
            });
        });
        
        closeEffectsBtn.addEventListener('click', () => {
            toggleEffectsPanel(false);
        });
        
        // Touch events for swipe gestures
        document.addEventListener('touchstart', (e) => {
            startX = e.touches[0].clientX;
            currentX = startX;
            isDragging = true;
        });
        
        document.addEventListener('touchmove', (e) => {
            if (!isDragging) return;
            currentX = e.touches[0].clientX;
            
            // Swipe from left edge to open
            if (startX < 50 && currentX > startX && !isEffectsOpen) {
                const diff = currentX - startX;
                if (diff > 20) {
                    effectsPanel.style.left = `-${100 - Math.min(100, diff)}%`;
                }
            }
            // Swipe from right to close when panel is open
            else if (isEffectsOpen && startX > window.innerWidth * 0.6 && currentX < startX) {
                const diff = startX - currentX;
                if (diff > 20) {
                    effectsPanel.style.left = `-${Math.min(100, diff)}%`;
                }
            }
        });
        
        document.addEventListener('touchend', () => {
            if (!isDragging) return;
            
            const diff = currentX - startX;
            
            if (startX < 50 && diff > 100 && !isEffectsOpen) {
                toggleEffectsPanel(true);
            } 
            else if (isEffectsOpen && startX > window.innerWidth * 0.6 && diff < -100) {
                toggleEffectsPanel(false);
            }
            else {
                effectsPanel.style.left = isEffectsOpen ? '0' : '-100%';
            }
            
            isDragging = false;
            startX = 0;
            currentX = 0;
        });
        
        // Click outside to close effects panel
        document.addEventListener('click', (e) => {
            if (isEffectsOpen && !effectsPanel.contains(e.target) && 
                e.target !== document.querySelector('.effect-btn') &&
                e.target !== document.querySelector('.white-effect-btn')) {
                toggleEffectsPanel(false);
            }
        });
        
        // Initialize with default color
        setTimeout(() => {
            setQuickColor('#87CEEB');
        }, 100);
    </script>
</body>
</html>
)rawliteral";

// Variables for effects
bool isPoweredOn = true;
bool isEffectRunning = false;
int currentEffect = 0;
int currentBrightness = 128;
uint32_t currentColor = strip.Color(135, 206, 235);
unsigned long lastEffectUpdate = 0;
int effectCounter = 0;
int effectPosition = 0;
int hueCounter = 0;

// Handle web requests
void handleRoot() {
  webServer.send(200, "text/html", index_html);
}

void handleColor() {
  if (webServer.hasArg("hex")) {
    String hexStr = webServer.arg("hex");
    long hexColor = strtol(hexStr.c_str(), NULL, 16);
    
    int r = (hexColor >> 16) & 0xFF;
    int g = (hexColor >> 8) & 0xFF;
    int b = hexColor & 0xFF;
    
    currentColor = strip.Color(r, g, b);
    
    // Stop any running effect
    isEffectRunning = false;
    
    // Set all LEDs to the selected color
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, currentColor);
    }
    strip.setBrightness(currentBrightness);
    strip.show();
    
    Serial.print("Color set: R=");
    Serial.print(r);
    Serial.print(" G=");
    Serial.print(g);
    Serial.print(" B=");
    Serial.println(b);
    
    webServer.send(200, "text/plain", "OK");
  } else {
    webServer.send(400, "text/plain", "Missing hex parameter");
  }
}

void handleBrightness() {
  if (webServer.hasArg("val")) {
    currentBrightness = webServer.arg("val").toInt();
    strip.setBrightness(currentBrightness);
    strip.show();
    
    Serial.print("Brightness set to: ");
    Serial.println(currentBrightness);
    
    webServer.send(200, "text/plain", "OK");
  } else {
    webServer.send(400, "text/plain", "Missing val parameter");
  }
}

void handleToggle() {
  isPoweredOn = !isPoweredOn;
  
  if (!isPoweredOn) {
    // Turn off all LEDs
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, 0);
    }
    isEffectRunning = false;
  } else {
    // Turn on with current color
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, currentColor);
    }
  }
  strip.show();
  
  Serial.print("Power toggled: ");
  Serial.println(isPoweredOn ? "ON" : "OFF");
  
  webServer.send(200, "text/plain", isPoweredOn ? "ON" : "OFF");
}

void handleEffect() {
  if (webServer.hasArg("id")) {
    currentEffect = webServer.arg("id").toInt();
    isEffectRunning = true;
    effectCounter = 0;
    effectPosition = 0;
    hueCounter = 0;
    
    Serial.print("Effect started: ");
    Serial.println(currentEffect);
    
    webServer.send(200, "text/plain", "Effect started");
  } else {
    webServer.send(400, "text/plain", "Missing id parameter");
  }
}

void handleNotFound() {
  String message = "File Not Found\n\n";
  message += "URI: ";
  message += webServer.uri();
  message += "\nMethod: ";
  message += (webServer.method() == HTTP_GET) ? "GET" : "POST";
  message += "\nArguments: ";
  message += webServer.args();
  message += "\n";
  
  for (uint8_t i = 0; i < webServer.args(); i++) {
    message += " " + webServer.argName(i) + ": " + webServer.arg(i) + "\n";
  }
  
  webServer.send(404, "text/plain", message);
}

// Utility functions
uint32_t Wheel(byte WheelPos) {
  WheelPos = 255 - WheelPos;
  if(WheelPos < 85) {
    return strip.Color(255 - WheelPos * 3, 0, WheelPos * 3);
  }
  if(WheelPos < 170) {
    WheelPos -= 85;
    return strip.Color(0, WheelPos * 3, 255 - WheelPos * 3);
  }
  WheelPos -= 170;
  return strip.Color(WheelPos * 3, 255 - WheelPos * 3, 0);
}

// ========== EFFECTS 0-59 ==========

// Effect 0: Solid Color
void effect0() {
  for (int i = 0; i < NUM_LEDS; i++) {
    strip.setPixelColor(i, currentColor);
  }
  strip.show();
}

// Effect 1: Rainbow
void effect1() {
  if (millis() - lastEffectUpdate > 20) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, Wheel((i + effectCounter) & 255));
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 256) effectCounter = 0;
  }
}

// Effect 2: Rainbow Cycle
void effect2() {
  if (millis() - lastEffectUpdate > 20) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, Wheel(((i * 256 / NUM_LEDS) + effectCounter) & 255));
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 256 * 5) effectCounter = 0;
  }
}

// Effect 3: Color Wipe
void effect3() {
  if (millis() - lastEffectUpdate > 50) {
    lastEffectUpdate = millis();
    strip.setPixelColor(effectPosition, currentColor);
    strip.show();
    effectPosition++;
    if (effectPosition >= NUM_LEDS) {
      effectPosition = 0;
      for (int j = 0; j < NUM_LEDS; j++) {
        strip.setPixelColor(j, 0);
      }
    }
  }
}

// Effect 4: Theater Chase
void effect4() {
  if (millis() - lastEffectUpdate > 100) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      if ((i + effectPosition) % 3 == 0) {
        strip.setPixelColor(i, currentColor);
      } else {
        strip.setPixelColor(i, 0);
      }
    }
    strip.show();
    effectPosition++;
    if (effectPosition >= 3) effectPosition = 0;
  }
}

// Effect 5: Blink
void effect5() {
  if (millis() - lastEffectUpdate > 500) {
    lastEffectUpdate = millis();
    if (effectCounter % 2 == 0) {
      for (int i = 0; i < NUM_LEDS; i++) {
        strip.setPixelColor(i, currentColor);
      }
    } else {
      for (int i = 0; i < NUM_LEDS; i++) {
        strip.setPixelColor(i, 0);
      }
    }
    strip.show();
    effectCounter++;
  }
}

// Effect 6: Running Lights
void effect6() {
  if (millis() - lastEffectUpdate > 50) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int brightness = sin8((i * 256 / NUM_LEDS) + effectCounter) / 2;
      strip.setPixelColor(i, strip.Color(
        (currentColor >> 16 & 0xFF) * brightness / 255,
        (currentColor >> 8 & 0xFF) * brightness / 255,
        (currentColor & 0xFF) * brightness / 255
      ));
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 256) effectCounter = 0;
  }
}

// Effect 7: Meteor
void effect7() {
  if (millis() - lastEffectUpdate > 30) {
    lastEffectUpdate = millis();
    // Fade all LEDs
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, strip.Color(
        (currentColor >> 16 & 0xFF) * 0.7,
        (currentColor >> 8 & 0xFF) * 0.7,
        (currentColor & 0xFF) * 0.7
      ));
    }
    // Draw meteor
    for (int i = 0; i < 5; i++) {
      int pos = (effectPosition - i + NUM_LEDS) % NUM_LEDS;
      int brightness = 255 - (i * 50);
      if (brightness > 0) {
        strip.setPixelColor(pos, strip.Color(
          (currentColor >> 16 & 0xFF) * brightness / 255,
          (currentColor >> 8 & 0xFF) * brightness / 255,
          (currentColor & 0xFF) * brightness / 255
        ));
      }
    }
    strip.show();
    effectPosition++;
    if (effectPosition >= NUM_LEDS) effectPosition = 0;
  }
}

// Effect 8: Twinkle
void effect8() {
  if (millis() - lastEffectUpdate > 100) {
    lastEffectUpdate = millis();
    // Randomly twinkle LEDs
    if (random(10) == 0) {
      int led = random(NUM_LEDS);
      strip.setPixelColor(led, currentColor);
    } else {
      // Fade all LEDs
      for (int i = 0; i < NUM_LEDS; i++) {
        uint32_t color = strip.getPixelColor(i);
        int r = (color >> 16) & 0xFF;
        int g = (color >> 8) & 0xFF;
        int b = color & 0xFF;
        r = r * 0.9;
        g = g * 0.9;
        b = b * 0.9;
        strip.setPixelColor(i, strip.Color(r, g, b));
      }
    }
    strip.show();
  }
}

// Effect 9: Cycling Wipe
void effect9() {
  if (millis() - lastEffectUpdate > 50) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      if (i == effectPosition) {
        strip.setPixelColor(i, currentColor);
      } else {
        strip.setPixelColor(i, Wheel((i * 256 / NUM_LEDS) & 255));
      }
    }
    strip.show();
    effectPosition++;
    if (effectPosition >= NUM_LEDS) effectPosition = 0;
  }
}

// Effect 10: Fire
void effect10() {
  if (millis() - lastEffectUpdate > 50) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int flicker = random(150, 255);
      int r = flicker;
      int g = flicker * 0.4;
      int b = flicker * 0.1;
      strip.setPixelColor(i, strip.Color(r, g, b));
    }
    strip.show();
  }
}

// Effect 11: Confetti
void effect11() {
  if (millis() - lastEffectUpdate > 50) {
    lastEffectUpdate = millis();
    // Fade all LEDs
    for (int i = 0; i < NUM_LEDS; i++) {
      uint32_t color = strip.getPixelColor(i);
      int r = (color >> 16) & 0xFF;
      int g = (color >> 8) & 0xFF;
      int b = color & 0xFF;
      r = r * 0.8;
      g = g * 0.8;
      b = b * 0.8;
      strip.setPixelColor(i, strip.Color(r, g, b));
    }
    // Add new confetti
    if (random(5) == 0) {
      int led = random(NUM_LEDS);
      strip.setPixelColor(led, Wheel(random(256)));
    }
    strip.show();
  }
}

// Effect 12: Police
void effect12() {
  if (millis() - lastEffectUpdate > 100) {
    lastEffectUpdate = millis();
    if (effectCounter % 4 < 2) {
      // Red
      for (int i = 0; i < NUM_LEDS; i++) {
        if (i % 2 == 0) strip.setPixelColor(i, strip.Color(255, 0, 0));
        else strip.setPixelColor(i, 0);
      }
    } else {
      // Blue
      for (int i = 0; i < NUM_LEDS; i++) {
        if (i % 2 == 1) strip.setPixelColor(i, strip.Color(0, 0, 255));
        else strip.setPixelColor(i, 0);
      }
    }
    strip.show();
    effectCounter++;
  }
}

// Effect 13: BPM
void effect13() {
  if (millis() - lastEffectUpdate > 60) {
    lastEffectUpdate = millis();
    int beat = sin8(effectCounter);
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, Wheel(beat + (i * 256 / NUM_LEDS)));
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 256) effectCounter = 0;
  }
}

// Effect 14: Strobe
void effect14() {
  if (millis() - lastEffectUpdate > 50) {
    lastEffectUpdate = millis();
    if (effectCounter % 2 == 0) {
      for (int i = 0; i < NUM_LEDS; i++) {
        strip.setPixelColor(i, strip.Color(255, 255, 255));
      }
    } else {
      for (int i = 0; i < NUM_LEDS; i++) {
        strip.setPixelColor(i, 0);
      }
    }
    strip.show();
    effectCounter++;
  }
}

// Effect 15: Waves
void effect15() {
  if (millis() - lastEffectUpdate > 30) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int wave = sin8((i * 16) + effectCounter);
      strip.setPixelColor(i, strip.Color(wave, wave/2, 255-wave));
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 256) effectCounter = 0;
  }
}

// Effect 16: Comet
void effect16() {
  if (millis() - lastEffectUpdate > 40) {
    lastEffectUpdate = millis();
    // Clear all
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, 0);
    }
    // Draw comet with tail
    for (int i = 0; i < 4; i++) {
      int pos = (effectPosition - i + NUM_LEDS) % NUM_LEDS;
      int brightness = 255 - (i * 60);
      if (brightness > 0) {
        strip.setPixelColor(pos, Wheel((effectCounter + i * 20) % 256));
      }
    }
    strip.show();
    effectPosition++;
    effectCounter += 5;
    if (effectPosition >= NUM_LEDS) effectPosition = 0;
  }
}

// Effect 17: Checkerboard
void effect17() {
  if (millis() - lastEffectUpdate > 500) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      if (((i / 4) + (i % 4) + effectCounter) % 2 == 0) {
        strip.setPixelColor(i, currentColor);
      } else {
        strip.setPixelColor(i, 0);
      }
    }
    strip.show();
    effectCounter++;
  }
}

// Effect 18: Split Color
void effect18() {
  for (int i = 0; i < NUM_LEDS; i++) {
    if (i < NUM_LEDS/2) {
      strip.setPixelColor(i, currentColor);
    } else {
      strip.setPixelColor(i, Wheel((effectCounter) % 256));
    }
  }
  strip.show();
  effectCounter++;
  if (effectCounter >= 256) effectCounter = 0;
  delay(50);
}

// Effect 19: Rainbow Fast
void effect19() {
  if (millis() - lastEffectUpdate > 10) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, Wheel((i + effectCounter) & 255));
    }
    strip.show();
    effectCounter += 3;
    if (effectCounter >= 256) effectCounter = 0;
  }
}

// Effect 20: Reverse Wipe
void effect20() {
  if (millis() - lastEffectUpdate > 50) {
    lastEffectUpdate = millis();
    strip.setPixelColor(NUM_LEDS - 1 - effectPosition, currentColor);
    strip.show();
    effectPosition++;
    if (effectPosition >= NUM_LEDS) {
      effectPosition = 0;
      for (int j = 0; j < NUM_LEDS; j++) {
        strip.setPixelColor(j, 0);
      }
    }
  }
}

// Effect 21: Theater Rainbow
void effect21() {
  if (millis() - lastEffectUpdate > 100) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      if ((i + effectPosition) % 3 == 0) {
        strip.setPixelColor(i, Wheel((i * 256 / NUM_LEDS) & 255));
      } else {
        strip.setPixelColor(i, 0);
      }
    }
    strip.show();
    effectPosition++;
    if (effectPosition >= 3) effectPosition = 0;
  }
}

// Effect 22: Twinkle Random
void effect22() {
  if (millis() - lastEffectUpdate > 80) {
    lastEffectUpdate = millis();
    // Fade all
    for (int i = 0; i < NUM_LEDS; i++) {
      uint32_t color = strip.getPixelColor(i);
      int r = (color >> 16) & 0xFF;
      int g = (color >> 8) & 0xFF;
      int b = color & 0xFF;
      r = r * 0.85;
      g = g * 0.85;
      b = b * 0.85;
      strip.setPixelColor(i, strip.Color(r, g, b));
    }
    // Random twinkle with random colors
    if (random(3) == 0) {
      int led = random(NUM_LEDS);
      strip.setPixelColor(led, Wheel(random(256)));
    }
    strip.show();
  }
}

// Effect 23: Pulse
void effect23() {
  if (millis() - lastEffectUpdate > 20) {
    lastEffectUpdate = millis();
    int pulse = sin8(effectCounter);
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, strip.Color(
        (currentColor >> 16 & 0xFF) * pulse / 255,
        (currentColor >> 8 & 0xFF) * pulse / 255,
        (currentColor & 0xFF) * pulse / 255
      ));
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 256) effectCounter = 0;
  }
}

// Effect 24: Sparkle
void effect24() {
  if (millis() - lastEffectUpdate > 50) {
    lastEffectUpdate = millis();
    // Set all to dim
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, strip.Color(10, 10, 10));
    }
    // Random sparkles
    for (int i = 0; i < 3; i++) {
      int led = random(NUM_LEDS);
      strip.setPixelColor(led, strip.Color(255, 255, 255));
    }
    strip.show();
  }
}

// Effect 25: Bounce
void effect25() {
  if (millis() - lastEffectUpdate > 50) {
    lastEffectUpdate = millis();
    // Clear all
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, 0);
    }
    // Bouncing ball
    int pos = abs((effectPosition % (NUM_LEDS * 2 - 2)) - (NUM_LEDS - 1));
    strip.setPixelColor(pos, currentColor);
    strip.show();
    effectPosition++;
    if (effectPosition >= NUM_LEDS * 2 - 2) effectPosition = 0;
  }
}

// Effect 26: Fade In Out
void effect26() {
  if (millis() - lastEffectUpdate > 20) {
    lastEffectUpdate = millis();
    int brightness = sin8(effectCounter);
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, strip.Color(
        (currentColor >> 16 & 0xFF) * brightness / 255,
        (currentColor >> 8 & 0xFF) * brightness / 255,
        (currentColor & 0xFF) * brightness / 255
      ));
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 256) effectCounter = 0;
  }
}

// Effect 27: Dual Chase
void effect27() {
  if (millis() - lastEffectUpdate > 80) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      if ((i + effectPosition) % 4 == 0) {
        strip.setPixelColor(i, currentColor);
      } else if ((i + effectPosition) % 4 == 2) {
        strip.setPixelColor(i, Wheel((effectCounter) % 256));
      } else {
        strip.setPixelColor(i, 0);
      }
    }
    strip.show();
    effectPosition++;
    effectCounter += 10;
    if (effectPosition >= 4) effectPosition = 0;
  }
}

// Effect 28: Rainbow Wave
void effect28() {
  if (millis() - lastEffectUpdate > 30) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int wave = sin8((i * 32) + effectCounter);
      strip.setPixelColor(i, Wheel(wave));
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 256) effectCounter = 0;
  }
}

// Effect 29: Meteor Rainbow
void effect29() {
  if (millis() - lastEffectUpdate > 30) {
    lastEffectUpdate = millis();
    // Fade all
    for (int i = 0; i < NUM_LEDS; i++) {
      uint32_t color = strip.getPixelColor(i);
      int r = (color >> 16) & 0xFF;
      int g = (color >> 8) & 0xFF;
      int b = color & 0xFF;
      r = r * 0.8;
      g = g * 0.8;
      b = b * 0.8;
      strip.setPixelColor(i, strip.Color(r, g, b));
    }
    // Meteor with rainbow tail
    for (int i = 0; i < 5; i++) {
      int pos = (effectPosition - i + NUM_LEDS) % NUM_LEDS;
      int brightness = 255 - (i * 50);
      if (brightness > 0) {
        strip.setPixelColor(pos, Wheel((effectCounter + i * 30) % 256));
      }
    }
    strip.show();
    effectPosition++;
    effectCounter += 5;
    if (effectPosition >= NUM_LEDS) effectPosition = 0;
  }
}

// Effect 30: Breath
void effect30() {
  if (millis() - lastEffectUpdate > 20) {
    lastEffectUpdate = millis();
    int breath = (exp(sin(effectCounter * 0.01)) - 0.36787944) * 108.0;
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, strip.Color(
        (currentColor >> 16 & 0xFF) * breath / 255,
        (currentColor >> 8 & 0xFF) * breath / 255,
        (currentColor & 0xFF) * breath / 255
      ));
    }
    strip.show();
    effectCounter++;
  }
}

// Effect 31: Spiral
void effect31() {
  if (millis() - lastEffectUpdate > 100) {
    lastEffectUpdate = millis();
    // Clear all
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, 0);
    }
    // Spiral pattern for 4x4 matrix
    int spiral[16] = {0, 1, 2, 3, 7, 11, 15, 14, 13, 12, 8, 4, 5, 6, 10, 9};
    for (int i = 0; i < 4; i++) {
      int pos = (spiral[(effectPosition + i) % 16]);
      strip.setPixelColor(pos, Wheel((effectCounter + i * 40) % 256));
    }
    strip.show();
    effectPosition++;
    effectCounter += 10;
    if (effectPosition >= 16) effectPosition = 0;
  }
}

// Effect 32: Random Flash
void effect32() {
  if (millis() - lastEffectUpdate > 200) {
    lastEffectUpdate = millis();
    // Clear all
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, 0);
    }
    // Flash random LEDs
    for (int i = 0; i < 4; i++) {
      int led = random(NUM_LEDS);
      strip.setPixelColor(led, Wheel(random(256)));
    }
    strip.show();
  }
}

// Effect 33: Alternate
void effect33() {
  if (millis() - lastEffectUpdate > 300) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      if ((i + effectCounter) % 2 == 0) {
        strip.setPixelColor(i, currentColor);
      } else {
        strip.setPixelColor(i, Wheel((effectCounter) % 256));
      }
    }
    strip.show();
    effectCounter++;
  }
}

// Effect 34: Color Chase
void effect34() {
  if (millis() - lastEffectUpdate > 80) {
    lastEffectUpdate = millis();
    // Clear all
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, 0);
    }
    // Chase with multiple colors
    for (int i = 0; i < 3; i++) {
      int pos = (effectPosition - i * 3 + NUM_LEDS) % NUM_LEDS;
      strip.setPixelColor(pos, Wheel((i * 85 + effectCounter) % 256));
    }
    strip.show();
    effectPosition++;
    effectCounter += 5;
    if (effectPosition >= NUM_LEDS) effectPosition = 0;
  }
}

// Effect 35: Double Comet
void effect35() {
  if (millis() - lastEffectUpdate > 40) {
    lastEffectUpdate = millis();
    // Clear all
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, 0);
    }
    // Two comets moving in opposite directions
    for (int i = 0; i < 4; i++) {
      int pos1 = (effectPosition + i) % NUM_LEDS;
      int pos2 = (NUM_LEDS - effectPosition - i + NUM_LEDS) % NUM_LEDS;
      int brightness = 255 - (i * 60);
      if (brightness > 0) {
        strip.setPixelColor(pos1, Wheel((effectCounter + i * 20) % 256));
        strip.setPixelColor(pos2, Wheel((effectCounter + 128 + i * 20) % 256));
      }
    }
    strip.show();
    effectPosition++;
    effectCounter += 5;
    if (effectPosition >= NUM_LEDS) effectPosition = 0;
  }
}

// Effect 36: Rainbow Bounce
void effect36() {
  if (millis() - lastEffectUpdate > 60) {
    lastEffectUpdate = millis();
    // Clear all
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, 0);
    }
    // Bouncing rainbow ball
    int pos = abs((effectPosition % (NUM_LEDS * 2 - 2)) - (NUM_LEDS - 1));
    strip.setPixelColor(pos, Wheel((effectCounter) % 256));
    strip.show();
    effectPosition++;
    effectCounter += 10;
    if (effectPosition >= NUM_LEDS * 2 - 2) effectPosition = 0;
  }
}

// Effect 37: Pulse Rainbow
void effect37() {
  if (millis() - lastEffectUpdate > 20) {
    lastEffectUpdate = millis();
    int pulse = sin8(effectCounter);
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, Wheel((i * 256 / NUM_LEDS + effectCounter) % 256));
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 256) effectCounter = 0;
  }
}

// Effect 38: Dense Sparkle
void effect38() {
  if (millis() - lastEffectUpdate > 30) {
    lastEffectUpdate = millis();
    // Set all to very dim
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, strip.Color(5, 5, 5));
    }
    // Many sparkles
    for (int i = 0; i < 8; i++) {
      int led = random(NUM_LEDS);
      strip.setPixelColor(led, Wheel(random(256)));
    }
    strip.show();
  }
}

// Effect 39: Dual Wave
void effect39() {
  if (millis() - lastEffectUpdate > 30) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int wave1 = sin8((i * 16) + effectCounter);
      int wave2 = sin8((i * 16) + effectCounter + 128);
      strip.setPixelColor(i, strip.Color(wave1, wave2, (wave1 + wave2) / 2));
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 256) effectCounter = 0;
  }
}

// Effect 40: Chase Rainbow
void effect40() {
  if (millis() - lastEffectUpdate > 60) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      if ((i + effectPosition) % 4 == 0) {
        strip.setPixelColor(i, Wheel((i * 256 / NUM_LEDS + effectCounter) % 256));
      } else {
        strip.setPixelColor(i, 0);
      }
    }
    strip.show();
    effectPosition++;
    effectCounter += 5;
    if (effectPosition >= 4) effectPosition = 0;
  }
}

// Effect 41: Dense Twinkle
void effect41() {
  if (millis() - lastEffectUpdate > 50) {
    lastEffectUpdate = millis();
    // Fade all quickly
    for (int i = 0; i < NUM_LEDS; i++) {
      uint32_t color = strip.getPixelColor(i);
      int r = (color >> 16) & 0xFF;
      int g = (color >> 8) & 0xFF;
      int b = color & 0xFF;
      r = r * 0.7;
      g = g * 0.7;
      b = b * 0.7;
      strip.setPixelColor(i, strip.Color(r, g, b));
    }
    // Many twinkles
    for (int i = 0; i < 6; i++) {
      if (random(2) == 0) {
        int led = random(NUM_LEDS);
        strip.setPixelColor(led, Wheel(random(256)));
      }
    }
    strip.show();
  }
}

// Effect 42: Moving Blocks
void effect42() {
  if (millis() - lastEffectUpdate > 200) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int block = (i / 4 + effectPosition) % 4;
      if (block == 0) strip.setPixelColor(i, currentColor);
      else if (block == 1) strip.setPixelColor(i, Wheel(85));
      else if (block == 2) strip.setPixelColor(i, Wheel(170));
      else strip.setPixelColor(i, 0);
    }
    strip.show();
    effectPosition++;
    if (effectPosition >= 4) effectPosition = 0;
  }
}

// Effect 43: Rainbow Spiral
void effect43() {
  if (millis() - lastEffectUpdate > 80) {
    lastEffectUpdate = millis();
    int spiral[16] = {0, 1, 2, 3, 7, 11, 15, 14, 13, 12, 8, 4, 5, 6, 10, 9};
    for (int i = 0; i < NUM_LEDS; i++) {
      int pos = spiral[i];
      strip.setPixelColor(pos, Wheel((i * 256 / NUM_LEDS + effectCounter) % 256));
    }
    strip.show();
    effectCounter += 3;
    if (effectCounter >= 256) effectCounter = 0;
  }
}

// Effect 44: Comet Rainbow
void effect44() {
  if (millis() - lastEffectUpdate > 40) {
    lastEffectUpdate = millis();
    // Fade all
    for (int i = 0; i < NUM_LEDS; i++) {
      uint32_t color = strip.getPixelColor(i);
      int r = (color >> 16) & 0xFF;
      int g = (color >> 8) & 0xFF;
      int b = color & 0xFF;
      r = r * 0.85;
      g = g * 0.85;
      b = b * 0.85;
      strip.setPixelColor(i, strip.Color(r, g, b));
    }
    // Rainbow comet
    for (int i = 0; i < 4; i++) {
      int pos = (effectPosition - i + NUM_LEDS) % NUM_LEDS;
      int brightness = 255 - (i * 60);
      if (brightness > 0) {
        strip.setPixelColor(pos, Wheel((effectCounter + i * 40) % 256));
      }
    }
    strip.show();
    effectPosition++;
    effectCounter += 8;
    if (effectPosition >= NUM_LEDS) effectPosition = 0;
  }
}

// Effect 45: Fast Pulse
void effect45() {
  if (millis() - lastEffectUpdate > 10) {
    lastEffectUpdate = millis();
    int pulse = sin8(effectCounter * 2);
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, strip.Color(
        (currentColor >> 16 & 0xFF) * pulse / 255,
        (currentColor >> 8 & 0xFF) * pulse / 255,
        (currentColor & 0xFF) * pulse / 255
      ));
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 128) effectCounter = 0;
  }
}

// Effect 46: Sparkle Rainbow
void effect46() {
  if (millis() - lastEffectUpdate > 40) {
    lastEffectUpdate = millis();
    // Dim all
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, strip.Color(15, 15, 15));
    }
    // Rainbow sparkles
    for (int i = 0; i < 4; i++) {
      int led = random(NUM_LEDS);
      strip.setPixelColor(led, Wheel(random(256)));
    }
    strip.show();
  }
}

// Effect 47: Alternate Rainbow
void effect47() {
  if (millis() - lastEffectUpdate > 200) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      if ((i + effectCounter) % 2 == 0) {
        strip.setPixelColor(i, Wheel((i * 256 / NUM_LEDS) % 256));
      } else {
        strip.setPixelColor(i, Wheel((i * 256 / NUM_LEDS + 128) % 256));
      }
    }
    strip.show();
    effectCounter++;
  }
}

// Effect 48: Slow Wave
void effect48() {
  if (millis() - lastEffectUpdate > 50) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int wave = sin8((i * 8) + effectCounter);
      strip.setPixelColor(i, strip.Color(wave, wave/3, 255-wave));
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 256) effectCounter = 0;
  }
}

// Effect 49: Triple Chase
void effect49() {
  if (millis() - lastEffectUpdate > 100) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      if ((i + effectPosition) % 3 == 0) {
        strip.setPixelColor(i, currentColor);
      } else if ((i + effectPosition) % 3 == 1) {
        strip.setPixelColor(i, Wheel(85));
      } else {
        strip.setPixelColor(i, Wheel(170));
      }
    }
    strip.show();
    effectPosition++;
    if (effectPosition >= 3) effectPosition = 0;
  }
}

// Effect 50: Bright Twinkle
void effect50() {
  if (millis() - lastEffectUpdate > 80) {
    lastEffectUpdate = millis();
    // Fade all
    for (int i = 0; i < NUM_LEDS; i++) {
      uint32_t color = strip.getPixelColor(i);
      int r = (color >> 16) & 0xFF;
      int g = (color >> 8) & 0xFF;
      int b = color & 0xFF;
      r = r * 0.6;
      g = g * 0.6;
      b = b * 0.6;
      strip.setPixelColor(i, strip.Color(r, g, b));
    }
    // Bright twinkles
    if (random(3) == 0) {
      int led = random(NUM_LEDS);
      strip.setPixelColor(led, strip.Color(255, 255, 255));
    }
    strip.show();
  }
}

// Effect 51: Rainbow Pulse
void effect51() {
  if (millis() - lastEffectUpdate > 30) {
    lastEffectUpdate = millis();
    int pulse = (sin8(effectCounter) + cos8(effectCounter)) / 2;
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, Wheel((i * 256 / NUM_LEDS + pulse) % 256));
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 256) effectCounter = 0;
  }
}

// Effect 52: Moving Dots
void effect52() {
  if (millis() - lastEffectUpdate > 150) {
    lastEffectUpdate = millis();
    // Clear all
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, 0);
    }
    // Moving dots
    for (int i = 0; i < 3; i++) {
      int pos = (effectPosition + i * 5) % NUM_LEDS;
      strip.setPixelColor(pos, Wheel((i * 85) % 256));
    }
    strip.show();
    effectPosition++;
    if (effectPosition >= NUM_LEDS) effectPosition = 0;
  }
}

// Effect 53: Multi Sparkle
void effect53() {
  if (millis() - lastEffectUpdate > 25) {
    lastEffectUpdate = millis();
    // Very fast fade
    for (int i = 0; i < NUM_LEDS; i++) {
      uint32_t color = strip.getPixelColor(i);
      int r = (color >> 16) & 0xFF;
      int g = (color >> 8) & 0xFF;
      int b = color & 0xFF;
      r = r * 0.5;
      g = g * 0.5;
      b = b * 0.5;
      strip.setPixelColor(i, strip.Color(r, g, b));
    }
    // Many sparkles
    for (int i = 0; i < 10; i++) {
      if (random(3) == 0) {
        int led = random(NUM_LEDS);
        strip.setPixelColor(led, Wheel(random(256)));
      }
    }
    strip.show();
  }
}

// Effect 54: Wave Rainbow
void effect54() {
  if (millis() - lastEffectUpdate > 40) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int wave = sin8((i * 24) + effectCounter);
      strip.setPixelColor(i, Wheel(wave));
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 256) effectCounter = 0;
  }
}

// Effect 55: Chase Blocks
void effect55() {
  if (millis() - lastEffectUpdate > 250) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int block = (i / 2 + effectPosition) % 8;
      if (block < 2) strip.setPixelColor(i, currentColor);
      else if (block < 4) strip.setPixelColor(i, Wheel(85));
      else if (block < 6) strip.setPixelColor(i, Wheel(170));
      else strip.setPixelColor(i, 0);
    }
    strip.show();
    effectPosition++;
    if (effectPosition >= 8) effectPosition = 0;
  }
}

// Effect 56: Rainbow Sparkle
void effect56() {
  if (millis() - lastEffectUpdate > 60) {
    lastEffectUpdate = millis();
    // Set background to rainbow
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, Wheel((i * 256 / NUM_LEDS + effectCounter) % 256));
    }
    // Add sparkles
    for (int i = 0; i < 2; i++) {
      if (random(5) == 0) {
        int led = random(NUM_LEDS);
        strip.setPixelColor(led, strip.Color(255, 255, 255));
      }
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 256) effectCounter = 0;
  }
}

// Effect 57: Alternate Blocks
void effect57() {
  if (millis() - lastEffectUpdate > 400) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int block = i / 2;
      if ((block + effectCounter) % 2 == 0) {
        strip.setPixelColor(i, currentColor);
      } else {
        strip.setPixelColor(i, Wheel((effectCounter) % 256));
      }
    }
    strip.show();
    effectCounter++;
  }
}

// Effect 58: Dual Comet
void effect58() {
  if (millis() - lastEffectUpdate > 35) {
    lastEffectUpdate = millis();
    // Clear all
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, 0);
    }
    // Two comets
    for (int i = 0; i < 3; i++) {
      int pos1 = (effectPosition + i) % NUM_LEDS;
      int pos2 = (effectPosition + 8 + i) % NUM_LEDS;
      int brightness = 255 - (i * 80);
      if (brightness > 0) {
        strip.setPixelColor(pos1, Wheel((effectCounter) % 256));
        strip.setPixelColor(pos2, Wheel((effectCounter + 128) % 256));
      }
    }
    strip.show();
    effectPosition++;
    effectCounter += 3;
    if (effectPosition >= NUM_LEDS) effectPosition = 0;
  }
}

// Effect 59: Slow Pulse
void effect59() {
  if (millis() - lastEffectUpdate > 40) {
    lastEffectUpdate = millis();
    int pulse = sin8(effectCounter / 2);
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, strip.Color(
        (currentColor >> 16 & 0xFF) * pulse / 255,
        (currentColor >> 8 & 0xFF) * pulse / 255,
        (currentColor & 0xFF) * pulse / 255
      ));
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 512) effectCounter = 0;
  }
}

// ========== ADDITIONAL EFFECTS 60-79 ==========

// Effect 60: Music Visualizer
void effect60() {
  if (millis() - lastEffectUpdate > 100) {
    lastEffectUpdate = millis();
    // Simulate music visualization with random heights
    for (int i = 0; i < NUM_LEDS; i++) {
      int height = random(0, 4);
      uint32_t color = Wheel((i * 256 / NUM_LEDS + hueCounter) % 256);
      
      // Light up LEDs based on "height"
      if (i % 4 >= (3 - height)) {
        strip.setPixelColor(i, color);
      } else {
        strip.setPixelColor(i, 0);
      }
    }
    strip.show();
    hueCounter += 5;
  }
}

// Effect 61: Rainbow Fire
void effect61() {
  if (millis() - lastEffectUpdate > 50) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int flicker = random(150, 255);
      int wave = sin8((i * 32) + effectCounter);
      strip.setPixelColor(i, strip.Color(
        flicker,
        wave * 0.6,
        (255 - wave) * 0.3
      ));
    }
    strip.show();
    effectCounter++;
  }
}

// Effect 62: Color Dance
void effect62() {
  if (millis() - lastEffectUpdate > 80) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int wave1 = sin8((i * 16) + effectCounter);
      int wave2 = sin8((i * 16) + effectCounter + 85);
      int wave3 = sin8((i * 16) + effectCounter + 170);
      strip.setPixelColor(i, strip.Color(wave1, wave2, wave3));
    }
    strip.show();
    effectCounter += 3;
  }
}

// Effect 63: Matrix Rain
void effect63() {
  if (millis() - lastEffectUpdate > 70) {
    lastEffectUpdate = millis();
    // Fade all
    for (int i = 0; i < NUM_LEDS; i++) {
      uint32_t color = strip.getPixelColor(i);
      int r = (color >> 16) & 0xFF;
      int g = (color >> 8) & 0xFF;
      int b = color & 0xFF;
      r = r * 0.3;
      g = g * 0.8;
      b = b * 0.3;
      strip.setPixelColor(i, strip.Color(r, g, b));
    }
    // New rain drops
    if (random(5) == 0) {
      int col = random(4);
      strip.setPixelColor(col, strip.Color(0, 255, 0));
    }
    strip.show();
  }
}

// Effect 64: Galaxy Spin
void effect64() {
  if (millis() - lastEffectUpdate > 60) {
    lastEffectUpdate = millis();
    // Spiral galaxy pattern
    int spiral[16] = {0, 1, 2, 3, 7, 11, 15, 14, 13, 12, 8, 4, 5, 6, 10, 9};
    for (int i = 0; i < NUM_LEDS; i++) {
      int pos = spiral[i];
      int brightness = sin8((i * 32) + effectCounter);
      strip.setPixelColor(pos, Wheel((i * 256 / NUM_LEDS + hueCounter) % 256));
    }
    strip.show();
    effectCounter += 2;
    hueCounter += 1;
  }
}

// Effect 65: Energy Pulse
void effect65() {
  if (millis() - lastEffectUpdate > 40) {
    lastEffectUpdate = millis();
    int pulse = sin8(effectCounter * 3);
    for (int i = 0; i < NUM_LEDS; i++) {
      int distance = abs(i - NUM_LEDS/2);
      int brightness = max(0, pulse - distance * 20);
      strip.setPixelColor(i, strip.Color(
        0,
        brightness,
        brightness * 0.7
      ));
    }
    strip.show();
    effectCounter++;
  }
}

// Effect 66: Water Ripple
void effect66() {
  if (millis() - lastEffectUpdate > 60) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int wave = sin8((i * 12) + effectCounter);
      strip.setPixelColor(i, strip.Color(
        0,
        wave * 0.3,
        wave
      ));
    }
    strip.show();
    effectCounter += 2;
  }
}

// Effect 67: Heart Beat
void effect67() {
  static int heartBeat = 0;
  if (millis() - lastEffectUpdate > 30) {
    lastEffectUpdate = millis();
    
    // Heart beat pattern
    int beat = sin8(heartBeat);
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, strip.Color(beat, 0, 0));
    }
    strip.show();
    
    heartBeat += 8;
    if (heartBeat >= 768) heartBeat = 0;
  }
}

// Effect 68: Christmas Lights
void effect68() {
  if (millis() - lastEffectUpdate > 200) {
    lastEffectUpdate = millis();
    // Alternate between red and green
    for (int i = 0; i < NUM_LEDS; i++) {
      if ((i + effectCounter) % 2 == 0) {
        strip.setPixelColor(i, strip.Color(255, 0, 0));
      } else {
        strip.setPixelColor(i, strip.Color(0, 255, 0));
      }
    }
    strip.show();
    effectCounter++;
  }
}

// Effect 69: Fireworks
void effect69() {
  if (millis() - lastEffectUpdate > 150) {
    lastEffectUpdate = millis();
    
    // Fade all
    for (int i = 0; i < NUM_LEDS; i++) {
      uint32_t color = strip.getPixelColor(i);
      int r = (color >> 16) & 0xFF;
      int g = (color >> 8) & 0xFF;
      int b = color & 0xFF;
      r = r * 0.7;
      g = g * 0.7;
      b = b * 0.7;
      strip.setPixelColor(i, strip.Color(r, g, b));
    }
    
    // Random fireworks
    if (random(10) == 0) {
      int center = random(NUM_LEDS);
      for (int i = 0; i < 3; i++) {
        int pos = (center + i) % NUM_LEDS;
        strip.setPixelColor(pos, Wheel(random(256)));
      }
    }
    strip.show();
  }
}

// Effect 70: Plasma Ball
void effect70() {
  if (millis() - lastEffectUpdate > 50) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int x = i % 4;
      int y = i / 4;
      int plasma = sin8(x * 32 + effectCounter) + 
                   sin8(y * 32 + effectCounter) + 
                   sin8((x + y) * 16 + effectCounter);
      strip.setPixelColor(i, Wheel(plasma));
    }
    strip.show();
    effectCounter++;
  }
}

// Effect 71: Lava Lamp
void effect71() {
  if (millis() - lastEffectUpdate > 80) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int x = i % 4;
      int lava = sin8(x * 64 + effectCounter * 2);
      strip.setPixelColor(i, strip.Color(
        255,
        lava * 0.4,
        lava * 0.1
      ));
    }
    strip.show();
    effectCounter++;
  }
}

// Effect 72: Aurora Borealis
void effect72() {
  if (millis() - lastEffectUpdate > 70) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int wave1 = sin8((i * 8) + effectCounter);
      int wave2 = sin8((i * 8) + effectCounter + 64);
      strip.setPixelColor(i, strip.Color(
        wave1 * 0.2,
        wave1,
        wave2
      ));
    }
    strip.show();
    effectCounter++;
  }
}

// Effect 73: Ocean Waves
void effect73() {
  if (millis() - lastEffectUpdate > 60) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int wave = sin8((i * 20) + effectCounter);
      strip.setPixelColor(i, strip.Color(
        0,
        wave * 0.3,
        wave
      ));
    }
    strip.show();
    effectCounter += 2;
  }
}

// Effect 74: Desert Sunset
void effect74() {
  if (millis() - lastEffectUpdate > 50) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int y = i / 4;
      int sunset = sin8(y * 64 + effectCounter);
      strip.setPixelColor(i, strip.Color(
        255,
        sunset * 0.6,
        0
      ));
    }
    strip.show();
    effectCounter++;
  }
}

// Effect 75: Northern Lights
void effect75() {
  if (millis() - lastEffectUpdate > 90) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int wave = sin8((i * 12) + effectCounter + random(-10, 10));
      strip.setPixelColor(i, strip.Color(
        wave * 0.1,
        wave,
        wave * 0.5
      ));
    }
    strip.show();
    effectCounter++;
  }
}

// Effect 76: Rainbow Tornado
void effect76() {
  if (millis() - lastEffectUpdate > 40) {
    lastEffectUpdate = millis();
    int spiral[16] = {0, 1, 2, 3, 7, 11, 15, 14, 13, 12, 8, 4, 5, 6, 10, 9};
    for (int i = 0; i < NUM_LEDS; i++) {
      int pos = spiral[(i + effectPosition) % 16];
      strip.setPixelColor(pos, Wheel((i * 256 / NUM_LEDS + effectCounter) % 256));
    }
    strip.show();
    effectPosition++;
    effectCounter += 5;
  }
}

// Effect 77: Color Tornado
void effect77() {
  if (millis() - lastEffectUpdate > 50) {
    lastEffectUpdate = millis();
    int spiral[16] = {0, 1, 2, 3, 7, 11, 15, 14, 13, 12, 8, 4, 5, 6, 10, 9};
    for (int i = 0; i < NUM_LEDS; i++) {
      int pos = spiral[(i + effectPosition) % 16];
      strip.setPixelColor(pos, currentColor);
    }
    strip.show();
    effectPosition++;
  }
}

// Effect 78: Sparkle Storm
void effect78() {
  if (millis() - lastEffectUpdate > 20) {
    lastEffectUpdate = millis();
    // Very fast fade
    for (int i = 0; i < NUM_LEDS; i++) {
      uint32_t color = strip.getPixelColor(i);
      int r = (color >> 16) & 0xFF;
      int g = (color >> 8) & 0xFF;
      int b = color & 0xFF;
      r = r * 0.4;
      g = g * 0.4;
      b = b * 0.4;
      strip.setPixelColor(i, strip.Color(r, g, b));
    }
    // Storm of sparkles
    for (int i = 0; i < 12; i++) {
      if (random(3) == 0) {
        int led = random(NUM_LEDS);
        strip.setPixelColor(led, Wheel(random(256)));
      }
    }
    strip.show();
  }
}

// Effect 79: Rainbow Explosion
void effect79() {
  if (millis() - lastEffectUpdate > 100) {
    lastEffectUpdate = millis();
    // Clear all
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, 0);
    }
    // Explosion from center
    for (int i = 0; i < 4; i++) {
      int pos1 = (8 + i) % NUM_LEDS;
      int pos2 = (7 - i) % NUM_LEDS;
      int brightness = 255 - (i * 60);
      if (brightness > 0) {
        strip.setPixelColor(pos1, Wheel((effectCounter + i * 40) % 256));
        strip.setPixelColor(pos2, Wheel((effectCounter + i * 40 + 128) % 256));
      }
    }
    strip.show();
    effectCounter += 10;
  }
}

// ========== WHITE EFFECTS 80-84 ==========

// Effect 80: Warm Glow
void effect80() {
  if (millis() - lastEffectUpdate > 30) {
    lastEffectUpdate = millis();
    int intensity = sin8(effectCounter);
    uint32_t warmWhite = strip.Color(
      map(intensity, 0, 255, 100, 255),
      map(intensity, 0, 255, 80, 200),
      map(intensity, 0, 255, 60, 150)
    );
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, warmWhite);
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 256) effectCounter = 0;
  }
}

// Effect 81: Cool Pulse
void effect81() {
  if (millis() - lastEffectUpdate > 40) {
    lastEffectUpdate = millis();
    int intensity = sin8(effectCounter * 2);
    uint32_t coolWhite = strip.Color(
      map(intensity, 0, 255, 80, 200),
      map(intensity, 0, 255, 100, 220),
      map(intensity, 0, 255, 120, 255)
    );
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, coolWhite);
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 128) effectCounter = 0;
  }
}

// Effect 82: White Strobe
void effect82() {
  if (millis() - lastEffectUpdate > 100) {
    lastEffectUpdate = millis();
    if (effectCounter % 2 == 0) {
      for (int i = 0; i < NUM_LEDS; i++) {
        strip.setPixelColor(i, strip.Color(255, 255, 255));
      }
    } else {
      for (int i = 0; i < NUM_LEDS; i++) {
        strip.setPixelColor(i, 0);
      }
    }
    strip.show();
    effectCounter++;
  }
}

// Effect 83: Soft Fade
void effect83() {
  if (millis() - lastEffectUpdate > 50) {
    lastEffectUpdate = millis();
    for (int i = 0; i < NUM_LEDS; i++) {
      int wave = sin8((i * 16) + effectCounter);
      uint32_t softWhite = strip.Color(
        wave,
        wave * 0.9,
        wave * 0.8
      );
      strip.setPixelColor(i, softWhite);
    }
    strip.show();
    effectCounter++;
    if (effectCounter >= 256) effectCounter = 0;
  }
}

// Effect 84: Candle Light
void effect84() {
  if (millis() - lastEffectUpdate > random(50, 150)) {
    lastEffectUpdate = millis();
    int flicker = random(150, 255);
    uint32_t candleColor = strip.Color(255, flicker * 0.6, flicker * 0.2);
    
    for (int i = 0; i < NUM_LEDS; i++) {
      int variation = random(-30, 30);
      strip.setPixelColor(i, strip.Color(
        constrain(255 + variation, 180, 255),
        constrain(flicker * 0.6 + variation, 60, 200),
        constrain(flicker * 0.2 + variation, 20, 100)
      ));
    }
    strip.show();
  }
}

// ========== AUTOMATIC MODE WHEN NO WIFI ==========
void runAutomaticMode() {
  static unsigned long lastAutoChange = 0;
  static int autoEffect = 0;
  
  if (millis() - lastAutoChange > 10000) { // Change effect every 10 seconds
    lastAutoChange = millis();
    autoEffect = random(0, 85); // Random effect from 0-84
    Serial.print("Auto mode - New effect: ");
    Serial.println(autoEffect);
  }
  
  // Run the selected effect
  switch(autoEffect) {
    // Effects 0-59
    case 0: effect0(); break;
    case 1: effect1(); break;
    case 2: effect2(); break;
    case 3: effect3(); break;
    case 4: effect4(); break;
    case 5: effect5(); break;
    case 6: effect6(); break;
    case 7: effect7(); break;
    case 8: effect8(); break;
    case 9: effect9(); break;
    case 10: effect10(); break;
    case 11: effect11(); break;
    case 12: effect12(); break;
    case 13: effect13(); break;
    case 14: effect14(); break;
    case 15: effect15(); break;
    case 16: effect16(); break;
    case 17: effect17(); break;
    case 18: effect18(); break;
    case 19: effect19(); break;
    case 20: effect20(); break;
    case 21: effect21(); break;
    case 22: effect22(); break;
    case 23: effect23(); break;
    case 24: effect24(); break;
    case 25: effect25(); break;
    case 26: effect26(); break;
    case 27: effect27(); break;
    case 28: effect28(); break;
    case 29: effect29(); break;
    case 30: effect30(); break;
    case 31: effect31(); break;
    case 32: effect32(); break;
    case 33: effect33(); break;
    case 34: effect34(); break;
    case 35: effect35(); break;
    case 36: effect36(); break;
    case 37: effect37(); break;
    case 38: effect38(); break;
    case 39: effect39(); break;
    case 40: effect40(); break;
    case 41: effect41(); break;
    case 42: effect42(); break;
    case 43: effect43(); break;
    case 44: effect44(); break;
    case 45: effect45(); break;
    case 46: effect46(); break;
    case 47: effect47(); break;
    case 48: effect48(); break;
    case 49: effect49(); break;
    case 50: effect50(); break;
    case 51: effect51(); break;
    case 52: effect52(); break;
    case 53: effect53(); break;
    case 54: effect54(); break;
    case 55: effect55(); break;
    case 56: effect56(); break;
    case 57: effect57(); break;
    case 58: effect58(); break;
    case 59: effect59(); break;
    
    // Additional Effects 60-79
    case 60: effect60(); break;
    case 61: effect61(); break;
    case 62: effect62(); break;
    case 63: effect63(); break;
    case 64: effect64(); break;
    case 65: effect65(); break;
    case 66: effect66(); break;
    case 67: effect67(); break;
    case 68: effect68(); break;
    case 69: effect69(); break;
    case 70: effect70(); break;
    case 71: effect71(); break;
    case 72: effect72(); break;
    case 73: effect73(); break;
    case 74: effect74(); break;
    case 75: effect75(); break;
    case 76: effect76(); break;
    case 77: effect77(); break;
    case 78: effect78(); break;
    case 79: effect79(); break;
    
    // White Effects 80-84
    case 80: effect80(); break;
    case 81: effect81(); break;
    case 82: effect82(); break;
    case 83: effect83(); break;
    case 84: effect84(); break;
    
    default: effect1(); break; // Default to rainbow
  }
}

void setup() {
  // Start serial communication
  Serial.begin(115200);
  Serial.println("\n\nStarting LED Matrix Controller...");
  
  // Initialize NeoPixel strip
  strip.begin();
  strip.show(); // Initialize all pixels to 'off'
  strip.setBrightness(currentBrightness);
  
  // Initial test sequence
  testSequence();
  
  // Try to setup WiFi Access Point
  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(apIP, gateway, subnet);
  
  if (WiFi.softAP(ssid, password)) {
    Serial.println("Access Point Started");
    Serial.print("SSID: ");
    Serial.println(ssid);
    Serial.print("IP Address: ");
    Serial.println(WiFi.softAPIP());
    
    // Setup web server routes only if WiFi works
    webServer.on("/", handleRoot);
    webServer.on("/color", handleColor);
    webServer.on("/brightness", handleBrightness);
    webServer.on("/toggle", handleToggle);
    webServer.on("/effect", handleEffect);
    webServer.onNotFound(handleNotFound);
    
    webServer.begin();
    Serial.println("HTTP server started");
    Serial.println("Connect to WiFi: " + String(ssid));
    Serial.println("Password: " + String(password));
    Serial.println("Then open: http://192.168.4.1");
  } else {
    Serial.println("Failed to start Access Point!");
    Serial.println("Running in automatic mode with random effects...");
  }
}

void loop() {
  // Check if WiFi is connected
  if (WiFi.softAPgetStationNum() > 0) {
    // Handle web requests if clients are connected
    webServer.handleClient();
    
    // Handle effects if one is running
    if (isPoweredOn && isEffectRunning) {
      switch(currentEffect) {
        // Effects 0-59
        case 0: effect0(); break;
        case 1: effect1(); break;
        case 2: effect2(); break;
        case 3: effect3(); break;
        case 4: effect4(); break;
        case 5: effect5(); break;
        case 6: effect6(); break;
        case 7: effect7(); break;
        case 8: effect8(); break;
        case 9: effect9(); break;
        case 10: effect10(); break;
        case 11: effect11(); break;
        case 12: effect12(); break;
        case 13: effect13(); break;
        case 14: effect14(); break;
        case 15: effect15(); break;
        case 16: effect16(); break;
        case 17: effect17(); break;
        case 18: effect18(); break;
        case 19: effect19(); break;
        case 20: effect20(); break;
        case 21: effect21(); break;
        case 22: effect22(); break;
        case 23: effect23(); break;
        case 24: effect24(); break;
        case 25: effect25(); break;
        case 26: effect26(); break;
        case 27: effect27(); break;
        case 28: effect28(); break;
        case 29: effect29(); break;
        case 30: effect30(); break;
        case 31: effect31(); break;
        case 32: effect32(); break;
        case 33: effect33(); break;
        case 34: effect34(); break;
        case 35: effect35(); break;
        case 36: effect36(); break;
        case 37: effect37(); break;
        case 38: effect38(); break;
        case 39: effect39(); break;
        case 40: effect40(); break;
        case 41: effect41(); break;
        case 42: effect42(); break;
        case 43: effect43(); break;
        case 44: effect44(); break;
        case 45: effect45(); break;
        case 46: effect46(); break;
        case 47: effect47(); break;
        case 48: effect48(); break;
        case 49: effect49(); break;
        case 50: effect50(); break;
        case 51: effect51(); break;
        case 52: effect52(); break;
        case 53: effect53(); break;
        case 54: effect54(); break;
        case 55: effect55(); break;
        case 56: effect56(); break;
        case 57: effect57(); break;
        case 58: effect58(); break;
        case 59: effect59(); break;
        
        // Additional Effects 60-79
        case 60: effect60(); break;
        case 61: effect61(); break;
        case 62: effect62(); break;
        case 63: effect63(); break;
        case 64: effect64(); break;
        case 65: effect65(); break;
        case 66: effect66(); break;
        case 67: effect67(); break;
        case 68: effect68(); break;
        case 69: effect69(); break;
        case 70: effect70(); break;
        case 71: effect71(); break;
        case 72: effect72(); break;
        case 73: effect73(); break;
        case 74: effect74(); break;
        case 75: effect75(); break;
        case 76: effect76(); break;
        case 77: effect77(); break;
        case 78: effect78(); break;
        case 79: effect79(); break;
        
        // White Effects 80-84
        case 80: effect80(); break;
        case 81: effect81(); break;
        case 82: effect82(); break;
        case 83: effect83(); break;
        case 84: effect84(); break;
        
        default: effect0(); break;
      }
    }
  } else {
    // No WiFi clients connected - run automatic mode
    if (isPoweredOn) {
      runAutomaticMode();
    } else {
      // Power is off
      for (int i = 0; i < NUM_LEDS; i++) {
        strip.setPixelColor(i, 0);
      }
      strip.show();
    }
  }
  
  // Small delay for stability
  delay(1);
}

void testSequence() {
  Serial.println("Testing LED Matrix...");
  
  // Quick test of colors
  uint32_t colors[] = {
    strip.Color(255, 0, 0),    // Red
    strip.Color(0, 255, 0),    // Green
    strip.Color(0, 0, 255),    // Blue
    strip.Color(255, 255, 255) // White
  };
  
  for (int c = 0; c < 4; c++) {
    for (int i = 0; i < NUM_LEDS; i++) {
      strip.setPixelColor(i, colors[c]);
    }
    strip.show();
    delay(200);
  }
  
  // Clear
  for (int i = 0; i < NUM_LEDS; i++) {
    strip.setPixelColor(i, 0);
  }
  strip.show();
  
  Serial.println("Test complete! Ready for operation.");
}