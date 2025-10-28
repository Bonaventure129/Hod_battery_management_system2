// =================================================================
// Web Interface HTML (Stored in PROGMEM)
// =================================================================

const char login_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html>
<head>
    <title>ESP32 Monitor - Login</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <style>
        @import url('https://fonts.googleapis.com/css2?family=Poppins:wght@400;600&display=swap');
        :root { --primary-color: #4a69bd; --bg-color: #f4f7f6; --card-bg: #ffffff; --text-color: #333; --error-color: #e74c3c; }
        body { font-family: 'Poppins', sans-serif; background-color: var(--bg-color); display: flex; align-items: center; justify-content: center; height: 100vh; margin: 0; }
        .login-container { background-color: var(--card-bg); padding: 2.5rem; border-radius: 12px; box-shadow: 0 10px 25px rgba(0,0,0,0.1); text-align: center; width: 340px; }
        .logo-container { display: flex; justify-content: center; align-items: center; gap: 1rem; margin-bottom: 1.5rem; }
        .logo-container img { max-height: 50px; }
        h1 { color: var(--primary-color); margin-top: 0; margin-bottom: 0.5rem; font-size: 1.8rem; }
        p { color: #777; margin-bottom: 2rem; }
        .input-group { position: relative; margin-bottom: 1.5rem; }
        input { width: 100%; padding: 12px 12px 12px 40px; border: 1px solid #ddd; border-radius: 8px; font-size: 1rem; transition: border-color 0.3s; box-sizing: border-box;}
        input:focus { border-color: var(--primary-color); outline: none; }
        .input-group svg { position: absolute; left: 12px; top: 50%; transform: translateY(-50%); width: 20px; height: 20px; color: #aaa; }
        .btn { background-color: var(--primary-color); color: white; border: none; padding: 12px; width: 100%; border-radius: 8px; font-size: 1.1rem; font-weight: 600; cursor: pointer; transition: background-color 0.3s; }
        .btn:hover { background-color: #5c7edc; }
        .error-msg { color: var(--error-color); margin-top: 1rem; font-size: 0.9rem; min-height: 1.2em;}
    </style>
</head>
<body>
    <div class="login-container">
        <div class="logo-container">
            <img src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAKoAAACqCAMAAAAKqCSwAAADAFBMVEUAAAD///8BAAABAQAwMDAyMjIBAAIBAgUEBQWXl5cBAgIHBwcCAwMMDAwBAQMGBgYDBAQBBQlCQkIJCQkAAQJvb28hISECDhoFSIECCxQEM1vu7u4ERHoBBg0EBghlZWVxcXHl5eWGhoa+vr4ERnwEOmcCER92dnZwcHBmZma6urqIiIgZGRn4+Pj+/v4GVZcCCREGWp/x8fEGWJwhQU8MFxyjo6OZmZnExMSWlpYNDQ0kJCR6enrCwsJsbGwRERHf39/39/cEKkwDFikGWZ4DHDMGT4wFCQsdO0c5OTlFRUX19fW2trbR0dG4uLjOzs7IyMiVlZU3NzcUFBTh4eGsrKxpaWkFQnUENFwDGS0DGzAGVpkiQlDDw8P6+voLCwsvLy8WFhYcHBzY2Njs7OwPDw9bW1vv7+8zMzP9/f2cnJwGUZEEP3AFTIYFPGoFR38GU5MEKEd+fn4OGyEDFCQFTYgGDA8UJy8WKzUbNUBQUFDW1tbe3t6kpKQeHh7U1NTS0tIqKipiYmLj4+M+Pj7b29uioqJMTEzBwcEFV5oEHzkDITwEMlkFPm4ENl8CDBgGVJYHDhEcOEMIDxIZMDsmTl0ZMjwmTFxcXFxXV1f7+/t7e3u9vb07OztSUlIjIyNzc3MgICDm5ua3t7fw8PCEhITX19dAQEB3d3f5+fnMzMwODg4EJkQFUI4DEiIxZHgqVWYgP0wEJkYTJi4fPUoGW6AELlIIERQYLjglSlkSJCwkSVcnJydWVlYXFxevr69JSUnp6ekxMTFZWVmMjIxHR0dOTk7AwMCpqalDQ0Pz8/OysrIFTIgEHjYFN2MEL1QFQHIFM1oELE8GW6EDHTURISgrV2kKExcoUmIiRFJUVFQMGB5oaGiBgYFra2ubm5uPj4+mpqa0tLS5ubmSkpKDg4NfX181NTUEMVcDJEAGR30vXG8GV5sLFhspTmAKFRkRIioVKTIsWGkQHyXFxcWgoKAFS4QELVEDJD8GX6czZ3sxYXUHZrYiRVORkZFISEgvbNFVAAAIp0lEQVR42u2Zd1RUxxrAZ+6qu95dtrhLUxZQpAhIVxBECB0RBSECgiAtapAWIQjZ0JGIhaYI2KNGsKA8C1hRsWIssQvGxGg05SUxxbxe7l1Qdvdi/oA9vn3nfL+/5s7MOfs7c7/55tu5CAEAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAGgaBDGCTxCExmuydW/9JS3CIOJqZpSdhDFMkhojqp+pt9zWz2CV6eL0lOVVi31FKhM2u2nIe7c7XGVr6qsvkhCI4EvN9hj4pFawlQLhzEKNUJX4+lXd0B+hGAxZafbXdRXnDBuuEUF6+FBaJUM/6tOMuYSGqYpWH9rDZux6AtmZ+lQQGqXKHu14a+D0xI708WWqxpeOotiYjPJ3yhu7yWGlyQgdv7SVHEZ3jHrGRYi3cPpmei/Sz4Fh6nr9f/qn32ejX3HtlrTfm33VtoWh+nnXgqSk7Q5GgotBY6jG9mLB5SBthL5sNud00D0OH+9EKGFW8xc8am4QPfeCmnZky5+zDSjG9/GpT7Zvv6tU7zuRiiprJL44/ZQJXh/ngq0unduAmwSWuDAfTcHrBY/xk0snZIs2IfSfIFx4EiErPPNcngl+wlLL649Il0r4EglfDkmyzdLsFSK0xTGTYKjuQGgyniqehzvphjmlusicUp0qmIknII9gWnV97OkFpbTqFwi9hyfz1KHqax9FqOSD1baV/Ql3ZYodQ3UcYk3XXqg1D7+DWB/KVXGBTqhc9UGvKrfj9IvGh7Tquyx1qbINItiqwWuXcrj/qdK2b1mVVGl296s2FjRO7VU1L39QgjehfFnIibcoQXWqmjn6MjfaVb1+fcK07+GPVGPfKyuzlKuOK7ApXOaGymOddWQF1mpV9cqwG6Bzb38BQMz1MRtAdXe82FVhVbt3LOqSq04LxaEcaufjLa4bHErVqSqJSGOmVCIyVSEo7DK+ZaryxhUYxSmo5rnJsFzVKHCMZxHiXsa7OkrwQ3Wqivy8mKqi1NWKxV96JFNV+AivpzJA/UvVTWhcr+oD3iNqeLNn1+PLIfgRSamS5Fm8TA2q+rZXmCdqpk+W4nNaBJ9QVi14MdmTSla/YZcXyzwp1Q24GxXJqLxqieegU0EytzzsnowCuxKtrbBs2dunbZrUEKq6y1VTlUj3m5s3lPpWp/OVTquGDe4uLu4zd5JNF+jGtp2csyaliNziUi88O+88cg11z+t0MWehsA+/Om7k/pGLy7YtHmpR9VZZZgPHlD3KryuyNwW8UmWJtSjE1Dkf19cQawkR4mgJqAa1pbiuXK6rQD5PyKVncNVyqjJWVT8jW19lzurxfE2orOyqKlQCwNf+ryqhm7aY0ARVUfYNlW1FrIw2U+pi663UCFXJ4uuq/02pYkqqnCRWaERpTeyxVQ1NosXxmsKyEhWOusqqoyy0jY0tjKxZl7QtjI21i08KOi3oRrdY3E31WGh3u5431tbWtpiTcMp4PgqcRg8+DROWywenDzrF6kavYNba9lGK627AqAGSEhO7Gp8mh+CSxLKgxqdas3B4YVnj2KKisY2yRFnj6dnvjk3CQSUFgRfxNM5X+DQ1a+Im60QbWaEnnhU/2FXlr/qOzai2VvnZKdQzKxhF4L/DEqjK1CO4uSFMZx6eoDWrsT75WUnS/PlJHweGPStxmB2vMxVfKNJxfRtP45rgpjCdEFyf4Olwbnde8yfWgw4Bb3vmeVWZYvrSX2KaLSWYpTXnMq06cToSb6BVY8tRfjitWuKGdDwdZiNUjGdwkLBXdQ4SW3Y1JIQ7bESBsgsnB63KT/OzU3Ulbh36luirq+xXoAHq1VeqcSbyVT3BLR9TclxB1QjP4CLOS1XesNL45G1420Kx21bh4DdWZcZVRghIRkf3Vn76fqvYzP9WX06wKsPFCqq40D2ppJg3/HWqvTdJL2JlxYIhZYErN70kBCNjjRdRfdIIP300gOoMHLJeJ6xf1ebi1yZJzh5n/lAVceeUTHTOH4oqP/Oml+otH5HleG0Ekl6vykIDqO4wWmSSjOL7ValYPR7eFfjaACCPD/cQ5udzA01wh+uQzgGvQ5FS1UMr0z5KNz3DmxhQNX5Xc0Ovat+2Oo8Syro2vlZVvG37CevfCoehcxOHkAHkv74iWs+bryzLXuwTrWc2wJ2VfFttwZauVADkxVl/JN9WDdwiGa069kzc/HBVVWOxdQh+h8oAowSn3vrAeoiHVouBfVqW4u6SXsn+20rpQDeBLGdshbZ+EpvnMQsnhuzqwsVawfgD912xDoFFSYuCQ4IbFyxEaAJ+TKl2YG2OJQ4P2RVk02Atw8HuhfKLjCHWLRW/++h5eeuL2Gy2VHdu5F7HVVnKy/xKtdP5PGLVO3dyOkNHjhw55eut3KYpU6iGuYerhbxnSzJCG6c8FCKe0cidqPwJPfh5gmACPRhaz1FDkTXXdO9y272pv6emREenXmtRvRvUkKvgvjCQtlzxWvnZN3uidEXM0a06GvXhQv5x5TVfWFgsBAD/XxD+dNTyFat5Ibun72hm197tG+DU1v7PVXvu1Fa/718XU3vg7g8/vD+J7Pn1+dolz3uOVrdVI3R03ZpJOW09zw0lTk7tbf49Ryf9dLvHv60tp7a2jX17yRvUFHI41Xf21QQEtO4/6HT/yL7v7+1fuvaXY+tyA5zW3fnlR0NUszYn5tjafe2GhvsDDtwPOPaP9r8H3K+7F3Nk//f31uxb+ua+3rJ6lizJrfup1Smm7mBd68EDR47m5jj9KyY3YE17TF3rz2vuovYl/jE17QcRql5X82tMztIjOccM239cF5Nbk5vTuvb2m0t4LJIkhQTiGPJ4HI7QkCUhCAlPyBNSz4Y8PkGlXiFJGHJIKlxJf3+hUEL6s3m8n516OEI+nyD9SU3fh4b+kIsAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAANB0/guIIYa6WGhDhgAAAABJRU5ErkJggg==">
            <img src="data:image/jpeg;base64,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">
        </div>
        <h1>Welcome Back</h1>
        <p>Login to access your dashboard</p>
        <form action="/login" method="POST">
            <div class="input-group">
                <svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><rect x="3" y="11" width="18" height="11" rx="2" ry="2"></rect><path d="M7 11V7a5 50 0 1 10 0v4"></path></svg>
                <input type="password" name="password" required placeholder="Password">
            </div>
            <button type="submit" class="btn">Login</button>
            <div class="error-msg">##ERROR_MSG##</div>
        </form>
    </div>
</body>
</html>
)rawliteral";

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML>
<html>
<head>
    <title>ESP32 Monitor</title>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <!-- NEW: MQTT Client Library -->
    <script src="https://unpkg.com/mqtt/dist/mqtt.min.js"></script>
    <style>
        @import url('https://fonts.googleapis.com/css2?family=Poppins:wght@400;600;700&display=swap');
        :root {
            --primary: #4a69bd; --secondary: #574b90; --bg: #f4f7f6; --card-bg: #ffffff; --text: #333; --label: #6c757d;
            --temp: #3867d6; --volt: #f7b731; --soc: #20bf6b; --current: #e15f41; --power: #9b59b6; --switch: #20bf6b; --switch-off: #6c757d;
        }
        body { font-family: 'Poppins', sans-serif; background-color: var(--bg); margin: 0; padding: 1.5rem; color: var(--text); }
        .container { max-width: 1200px; margin: 0 auto; }
        .header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 1.5rem; }
        .header h1 { margin: 0; font-size: 1.8rem; color: var(--primary); }
        .header-left { display: flex; align-items: center; gap: 1rem; }
        .header a { text-decoration: none; background-color: #e74c3c; color: white; padding: 0.5rem 1rem; border-radius: 8px; font-weight: 600; }
        .status-dot { width: 12px; height: 12px; border-radius: 50%; background-color: var(--switch-off); }
        .status-dot.connected { background-color: var(--soc); }
        
        .tabs { display: flex; flex-wrap: wrap; border-bottom: 2px solid #dee2e6; margin-bottom: 1.5rem; }
        .tab-link { padding: 1rem 1.5rem; cursor: pointer; border: none; background: none; font-size: 1.1rem; font-weight: 600; color: var(--label); position: relative; }
        .tab-link.active { color: var(--primary); }
        .tab-link.active::after { content: ''; position: absolute; bottom: -2px; left: 0; right: 0; height: 2px; background-color: var(--primary); }
        .tab-content { display: none; width: 100%; }
        .tab-content.active { display: block; animation: fadeIn 0.5s; }
        @keyframes fadeIn { from { opacity: 0; } to { opacity: 1; } }

        .dashboard-grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(280px, 1fr)); gap: 1.5rem; }
        .card { background-color: var(--card-bg); border-radius: 12px; box-shadow: 0 4px 15px rgba(0,0,0,0.05); padding: 1.5rem; text-align: center; }
        .card-title { font-size: 0.9rem; font-weight: 600; color: var(--label); margin: 0 0 1rem 0; text-transform: uppercase; letter-spacing: 1px; }
        .card-main { display: flex; align-items: center; justify-content: center; gap: 1rem; margin-bottom: 1rem;}
        .card-icon svg { width: 40px; height: 40px; }
        .card-value { font-size: 2.5rem; font-weight: 700; line-height: 1; }
        .card-unit { font-size: 1rem; font-weight: 600; color: var(--label); }
        .card-footer { font-size: 0.8rem; color: #adb5bd; }

        .temp .card-value, .temp .card-icon { color: var(--temp); } .volt .card-value, .volt .card-icon { color: var(--volt); }
        .soc .card-value, .soc .card-icon { color: var(--soc); } .curr .card-value, .curr .card-icon { color: var(--current); }
        .power .card-value, .power .card-icon { color: var(--power); }
        
        .relay-card a { text-decoration: none; }
        .relay-state { width: 100px; height: 100px; border-radius: 50%; margin: 0.5rem auto; display: flex; align-items: center; justify-content: center; transition: all 0.3s; }
        .relay-state svg { color: white; width: 48px; height: 48px; }
        .relay-on .relay-state { background-color: var(--switch); box-shadow: 0 0 15px var(--switch); }
        .relay-off .relay-state { background-color: var(--switch-off); }
        .relay-status { font-weight: 600; margin-top: 1rem; font-size: 1.1rem; }
        .relay-on .relay-status { color: var(--switch); } .relay-off .relay-status { color: var(--switch-off); }

        .map-container iframe { width: 100%; height: 60vh; border: none; border-radius: 8px; }
        .map-container .button { background-color: var(--primary); color: white; padding: 10px 15px; border-radius: 5px; text-decoration: none; font-weight: bold; display: inline-block; }

        .settings-grid { display: grid; grid-template-columns: 1fr; gap: 1.5rem; }
        @media (min-width: 992px) { .settings-grid { grid-template-columns: 1fr 1fr; } }
        .settings-card { background-color: var(--card-bg); border-radius: 12px; padding: 2rem; }
        .settings-header { display: flex; align-items: center; gap: 1rem; margin-bottom: 1.5rem; color: var(--primary); }
        .settings-header svg { width: 28px; height: 28px; }
        .form-group { margin-bottom: 1.5rem; }
        .form-group label { display: block; font-weight: 600; margin-bottom: 0.5rem; }
        .form-group input, .form-group select { width: 100%; padding: 10px; border: 1px solid #ddd; border-radius: 8px; box-sizing: border-box; }
        .form-group small { font-size: 0.8rem; color: var(--label); }
        .password-group { display:flex; align-items:center; gap: 10px; }
        .password-group input { flex-grow: 1; }
        .password-group label { display:flex; align-items:center; gap: 5px; margin: 0; font-weight: normal; }
        .btn-save { background-color: var(--primary); color: white; padding: 12px 20px; border: none; border-radius: 8px; font-size: 1rem; font-weight: 600; cursor: pointer; }
        .main-footer { text-align: center; margin-top: 2rem; color: var(--label); font-size: 0.9rem; }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <div class="header-left">
                <h1>ESP32 Monitor</h1>
                <div id="mqtt-status-dot" class="status-dot" title="MQTT Connection Status"></div>
            </div>
            <a href="/logout">Logout</a>
        </div>
        <div class="tabs">
            <button class="tab-link active" onclick="openTab(event, 'Dashboard')">Dashboard</button>
            <button class="tab-link" onclick="openTab(event, 'Map')">Map</button>
            <button class="tab-link" onclick="openTab(event, 'MQTT')">MQTT</button>
            <button class="tab-link" onclick="openTab(event, 'Settings')">Settings</button>
        </div>

        <div id="Dashboard" class="tab-content active">
            <div class="dashboard-grid">
                <div class="card temp"><div class="card-title">Temperature</div><div class="card-main"><div class="card-icon"><svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M14 14.76V3.5a2.5 2.5 0 0 0-5 0v11.26a4.5 4.5 0 1 0 5 0z"/></svg></div><div><span id="temp" class="card-value">...</span><span class="card-unit">°C</span></div></div><div class="card-footer"><span id="time-label">...</span>: <span id="time-value">...</span></div></div>
                <div class="card volt"><div class="card-title">Battery Voltage</div><div class="card-main"><div class="card-icon"><svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M13 2L3 14h9l-1 8 10-12h-9l1-8z"/></svg></div><div><span id="v1" class="card-value">...</span><span class="card-unit">V</span></div></div><div class="card-footer">8S LiFePO4 (INA226)</div></div>
                <div class="card soc"><div class="card-title">Battery SOC</div><div class="card-main"><div class="card-icon"><svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="3" y="6" width="18" height="12" rx="2"/><path d="M21 12h-2"/></svg></div><div><span id="soc1" class="card-value">...</span><span class="card-unit">%</span></div></div><div class="card-footer">State of Charge</div></div>
                <div class="card curr"><div class="card-title">Battery Current</div><div class="card-main"><div class="card-icon"><svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="10"/><path d="M12 2v20M2 12h20"/></svg></div><div><span id="c1" class="card-value">...</span><span class="card-unit">A</span></div></div><div class="card-footer">Amperage (ACS712)</div></div>
                <div class="card power"><div class="card-title">Battery Power</div><div class="card-main"><div class="card-icon"><svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><polygon points="13 2 3 14 12 14 11 22 21 10 12 10 13 2"></polygon></svg></div><div><span id="p1" class="card-value">...</span><span class="card-unit">W</span></div></div><div class="card-footer">Calculated (V * A)</div></div>
                <div id="relay-card" class="card relay-card"><a href="/relay"><div class="card-title">Relay Control</div><div class="relay-state"><svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M18.36 6.64a9 9 0 1 1-12.73 0"/><line x1="12" y1="2" x2="12" y2="12"></line></svg></div><div id="relay-status" class="relay-status">...</div></a></div>
            </div>
        </div>

        <div id="Map" class="tab-content"><div id="map-container" class="map-container"></div></div>

        <div id="MQTT" class="tab-content">
            <form action="/save-mqtt" method="POST">
                <div class="settings-grid" style="grid-template-columns: 1fr;">
                     <div class="settings-card">
                        <div class="settings-header"><svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M18 8A6 6 0 0 0 6 8c0 7-3 9-3 9h18s-3-2-3-9"></path><path d="M13.73 21a2 2 0 0 1-3.46 0"></path><path d="M2 8c0-2.2.7-4.3 2-6"></path><path d="M22 8c0-2.2-.7-4.3-2-6"></path></svg><h2>MQTT Configuration (Web Client)</h2></div>
                        <div class="form-group"><label for="mqtt_broker">Broker WebSocket URL</label><input type="text" id="mqtt_broker" name="mqtt_broker" value="##MQTT_BROKER##" placeholder="e.g., ws://broker.hivemq.com"><small>Must be a WebSocket URL (ws:// or wss://)</small></div>
                        <!-- UPDATED: Port fields -->
                        <div class="form-group"><label for="mqtt_port">Broker WebSocket Port (for Webpage)</label><input type="text" id="mqtt_port" name="mqtt_port" value="##MQTT_PORT##" placeholder="e.g., 9001 or 8083"><small>WebSocket port (e.g., 9001 for HiveMQ)</small></div>
                        <div class="form-group"><label for="mqtt_std_port">MQTT Standard Port (for ESP32)</label><input type="text" id="mqtt_std_port" name="mqtt_std_port" value="##MQTT_STD_PORT##" placeholder="e.g., 1883"><small>Standard MQTT port (e.g., 1883) for the device itself.</small></div>
                        <!-- END UPDATE -->
                        <div class="form-group"><label for="mqtt_device">Device Name (for Topic)</label><input type="text" id="mqtt_device" name="mqtt_device" value="##MQTT_DEVICE##"><small>Data will be published to `[device_name]/data`</small></div>
                        <div class="form-group"><label for="mqtt_user">Username (Optional)</label><input type="text" id="mqtt_user" name="mqtt_user" value="##MQTT_USER##"></div>
                        <div class="form-group"><label for="mqtt_pass">Password (Optional)</label><input type="password" id="mqtt_pass" name="mqtt_pass" value="##MQTT_PASS##"></div>
                        <button type="submit" class="btn-save">Save MQTT Settings</button>
                     </div>
                </div>
            </form>
        </div>

        <div id="Settings" class="tab-content">
            <form action="/save-settings" method="POST">
                <div class="settings-grid">
                    <div class="settings-card">
                        <div class="settings-header"><svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M5 12.55a11 11 0 0 1 14.08 0"/><path d="M1.42 9a16 16 0 0 1 21.16 0"/><path d="M8.53 16.11a6 6 0 0 1 6.95 0"/><line x1="12" y1="20" x2="12.01" y2="20"/></svg><h2>Network</h2></div>
                        <div class="form-group"><label for="wifi_mode">Wi-Fi Mode</label><select id="wifi_mode" name="wifi_mode"><option value="sta" ##WIFI_MODE_STA##>STA (Connect to Wi-Fi)</option><option value="ap" ##WIFI_MODE_AP##>AP (Access Point Only)</option></select></div>
                        <div class="form-group"><label for="ssid">Wi-Fi SSID (for STA mode)</label><input type="text" id="ssid" name="ssid" value="##WIFI_SSID##"></div>
                        <div class="form-group"><label for="pass">Wi-Fi Password</label><div class="password-group"><input type="password" id="pass" name="pass" value="##WIFI_PASS##"><label><input type="checkbox" onclick="togglePassword('pass')">Show</label></div></div>
                    </div>
                    <div class="settings-card">
                        <div class="settings-header"><svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="3" y="11" width="18" height="11" rx="2"/><path d="M7 11V7a5 5 0 0 1 10 0v4"/></svg><h2>Security</h2></div>
                        <div class="form-group"><label for="new_pass">Dashboard Password</label><div class="password-group"><input type="password" id="new_pass" name="new_pass" placeholder="Leave blank to keep current"><label><input type="checkbox" onclick="togglePassword('new_pass')">Show</label></div></div>
                    </div>
                    <div style="grid-column: 1 / -1; text-align: center; margin-top: 1rem;">
                        <button type="submit" class="btn-save">Save Network & Security & Restart</button>
                    </div>
                </div>
            </form>
        </div>

        <footer class="main-footer">Powered by Conrad Robotics</footer>
    </div>

    <script>
        // Store dashboard data globally to compare for MQTT relay commands
        let currentDashboardData = { relay: false };
        let currentLat = 0, currentLng = 0;

        // --- NEW: MQTT Configuration ---
        const mqttSettings = {
            brokerUrl: '##MQTT_BROKER##',
            port: parseInt('##MQTT_PORT##') || 9001, // This is the WEB_SOCKET port
            user: '##MQTT_USER##',
            pass: '##MQTT_PASS##',
            device: '##MQTT_DEVICE##'
        };
        let mqttClient = null;
        const mqttStatusDot = document.getElementById('mqtt-status-dot');

        function connectMqtt() {
            if (!mqttSettings.brokerUrl || !mqttSettings.device) {
                console.log("Webpage MQTT settings incomplete. Skipping connection.");
                return;
            }

            // Ensure brokerUrl includes ws:// or wss://
            let fullBrokerUrl = mqttSettings.brokerUrl;
            if (!fullBrokerUrl.startsWith('ws://') && !fullBrokerUrl.startsWith('wss://')) {
                console.warn("MQTT Broker URL does not start with ws:// or wss://. Prepending 'ws://'");
                fullBrokerUrl = 'ws://' + fullBrokerUrl;
            }
            
            // Add port to URL if not already present
            if (fullBrokerUrl.match(/:\d+$/) === null) {
                 fullBrokerUrl = `${fullBrokerUrl}:${mqttSettings.port}`;
            }

            console.log(`Attempting Webpage MQTT connection to: ${fullBrokerUrl}`);
            
            const options = {
                username: mqttSettings.user,
                password: mqttSettings.pass,
                clientId: 'esp32-monitor-web-' + Math.random().toString(16).substr(2, 8),
                connectTimeout: 5000
            };

            try {
                mqttClient = mqtt.connect(fullBrokerUrl, options);
            } catch (error) {
                console.error("Webpage MQTT connection failed:", error);
                mqttStatusDot.classList.remove('connected');
                return;
            }

            mqttClient.on('connect', () => {
                console.log('Webpage MQTT Connected!');
                mqttStatusDot.classList.add('connected');
                
                // Subscribe to the main data topic (from ESP32)
                const dataTopic = `${mqttSettings.device}/data`;
                 mqttClient.subscribe(dataTopic, { qos: 0 }, (err) => {
                    if (!err) {
                        console.log(`Webpage subscribed to ${dataTopic}`);
                    }
                });
                // Subscribe to the relay status topic (from ESP32)
                const relayStatusTopic = `${mqttSettings.device}/relay`;
                 mqttClient.subscribe(relayStatusTopic, { qos: 0 }, (err) => {
                    if (!err) {
                        console.log(`Webpage subscribed to ${relayStatusTopic}`);
                    }
                });
            });

            mqttClient.on('error', (err) => {
                console.error('Webpage MQTT Error:', err);
                mqttStatusDot.classList.remove('connected');
            });

            mqttClient.on('close', () => {
                console.log('Webpage MQTT Disconnected.');
                mqttStatusDot.classList.remove('connected');
            });

            mqttClient.on('message', (topic, message) => {
                const msg = message.toString();
                console.log(`Webpage MQTT Message received on ${topic}`);
                
                const dataTopic = `${mqttSettings.device}/data`;
                const relayStatusTopic = `${mqttSettings.device}/relay`;

                if (topic === dataTopic) {
                    // This webpage can ALSO receive data from the ESP32's own MQTT publish
                    try {
                        const data = JSON.parse(msg);
                        // Update dashboard with this new data
                        updateDashboardUI(data); 
                    } catch(e) {
                        console.warn("Could not parse MQTT data topic", e);
                    }
                } else if (topic === relayStatusTopic) {
                    // Handle simple relay status updates
                    const isOn = (msg === '1' || msg.toLowerCase() === 'on');
                    updateRelayUI(isOn);
                }
            });
        }
        // --- END MQTT ---

        function openTab(evt, tabName) {
            let i, tabcontent, tablinks;
            tabcontent = document.getElementsByClassName("tab-content");
            for (i = 0; i < tabcontent.length; i++) { tabcontent[i].style.display = "none"; }
            tablinks = document.getElementsByClassName("tab-link");
            for (i = 0; i < tablinks.length; i++) { tablinks[i].className = tablinks[i].className.replace(" active", ""); }
            document.getElementById(tabName).style.display = "block";
            evt.currentTarget.className += " active";
        }

        function togglePassword(id) {
            const el = document.getElementById(id);
            el.type = (el.type === "password") ? "text" : "password";
        }

        document.addEventListener('DOMContentLoaded', () => {
            document.querySelector('.tab-link').click();
            fetchDataAndUpdate(); // Initial update
            setInterval(fetchDataAndUpdate, 5000); // Update every 5 seconds
            connectMqtt(); // Attempt MQTT connection on load

            // Handle relay click
            document.getElementById('relay-card').addEventListener('click', (e) => {
                e.preventDefault(); // Stop the browser from following the href="/relay"
                
                // Optimistically update UI
                const newState = !currentDashboardData.relay;
                updateRelayUI(newState); 

                // Send command via MQTT if connected
                if (mqttClient && mqttClient.connected) {
                    const relaySetTopic = `${mqttSettings.device}/relay/set`;
                    mqttClient.publish(relaySetTopic, newState ? "1" : "0");
                    console.log(`Webpage publishing to ${relaySetTopic}: ${newState ? "1" : "0"}`);
                } else {
                    // Fallback to HTTP if MQTT is not connected
                    console.log("MQTT not connected. Falling back to HTTP /relay command.");
                    fetch('/relay')
                        .then(response => response.json())
                        .then(data => updateDashboardUI(data)) // Re-sync with official state
                        .catch(error => {
                            console.error('Error fetching data via /relay:', error);
                            updateRelayUI(!newState); // Revert UI on error
                        });
                }
            });
        });

        // This function fetches data from the ESP32 /data endpoint
        function fetchDataAndUpdate() {
            fetch('/data')
                .then(response => response.json())
                .then(data => {                    
                    // Update the UI
                    updateDashboardUI(data);

                    // Publish data to MQTT (This webpage does NOT publish data, it only listens)
                })
                .catch(error => console.error('Error fetching data:', error));
        }
        
        // This function updates the relay UI
        function updateRelayUI(isOn) {
            currentDashboardData.relay = isOn; // Update global state
            document.getElementById('relay-status').innerText = isOn ? 'ON' : 'OFF';
            const relayCard = document.getElementById('relay-card');
            relayCard.className = isOn ? 'card relay-card relay-on' : 'card relay-card relay-off';
        }

        // This function updates the UI from a data object
        // It can be called by fetchDataAndUpdate OR the MQTT onMessage handler
        function updateDashboardUI(data) {
             // Update global data object
            currentDashboardData.relay = data.relay; // Always update relay state
            
            document.getElementById('temp').innerText = (data.temp || 0).toFixed(2);
            document.getElementById('v1').innerText = (data.v1 || data.voltage || 0).toFixed(2);
            document.getElementById('soc1').innerText = (data.soc1 || data.soc || 0).toFixed(0);
            document.getElementById('c1').innerText = (data.c1 || data.current || 0).toFixed(2);
            document.getElementById('p1').innerText = (data.p1 || data.power || 0).toFixed(1);
            
            updateRelayUI(data.relay); // Use the dedicated function
            
            // Time label is only provided by /data endpoint
            if(data.timeLabel) {
                document.getElementById('time-label').innerText = data.timeLabel;
                document.getElementById('time-value').innerText = data.timeValue;
            }

            const lat = data.lat || 0;
            const lng = data.lng || 0;
            
            if (lat !== 0 && (lat !== currentLat || lng !== currentLng)) {
                currentLat = lat;
                currentLng = lng;
                if(data.mapWidget) {
                    document.getElementById('map-container').innerHTML = data.mapWidget;
                } else {
                     document.getElementById('map-container').innerHTML = `<iframe src='https://maps.google.com/maps?q=${lat},${lng}&z=15&output=embed'></iframe>`;
                }
            }
        }
    </script>
</body>
</html>
)rawliteral";

