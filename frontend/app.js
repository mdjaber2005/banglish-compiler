const BACKEND_URL = window.location.hostname === 'localhost' ||
                    window.location.hostname === '127.0.0.1'
                    ? ''                                     // local server
                    : 'https://YOUR-RENDER-SERVICE.onrender.com'; // replace after deploy

const code = document.getElementById('code');
const input = document.getElementById('input');
const output = document.getElementById('output');
const status = document.getElementById('status');
const gutter = document.getElementById('gutter');

function updateGutter() {
  const n = code.value.split('\n').length;
  gutter.textContent = Array.from({ length: n }, (_, i) => i + 1).join('\n');
  gutter.scrollTop = code.scrollTop;
}
code.addEventListener('input', updateGutter);
code.addEventListener('scroll', () => gutter.scrollTop = code.scrollTop);
updateGutter();

document.getElementById('btn-sample').onclick = () => {
  code.value = `// Factorial in Banglish
kaj fact(n) {
  jodi (n <= 1) {
    ferot 1;
  }
  ferot n * fact(n - 1);
}

dhoro x = 5;
likho(fact(x));
`;
  updateGutter();
};

document.getElementById('btn-clear').onclick = () => {
  code.value = ''; output.textContent = ''; updateGutter();
  status.textContent = 'idle'; status.className = 'badge';
};

document.getElementById('btn-run').onclick = async () => {
  status.textContent = 'running...'; status.className = 'badge';
  output.textContent = '';
  try {
    const res = await fetch(`${BACKEND_URL}/compile`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ code: code.value, input: input.value })
    });
    const data = await res.json();
    if (data.success) {
      output.style.color = '#b8f5c2';
      output.textContent = data.output || '(no output)';
      status.textContent = 'success';
      status.className = 'badge ok';
    } else {
      output.style.color = '#ff9a9a';
      output.textContent = data.error;
      status.textContent = 'error';
      status.className = 'badge err';
    }
  } catch (e) {
    output.style.color = '#ff9a9a';
    output.textContent = 'Server unreachable: ' + e.message;
    status.textContent = 'offline';
    status.className = 'badge err';
  }
};

document.getElementById('btn-tokens').onclick = async () => {
  try {
    const res = await fetch(`${BACKEND_URL}/compile`, {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ code: code.value, input: '' })
    });
    const data = await res.json();
    document.getElementById('modal-title').textContent = 'Token Stream';
    document.getElementById('modal-content').textContent = data.tokens
      ? JSON.stringify(data.tokens, null, 2)
      : (data.error || 'no tokens');
    document.getElementById('modal').classList.add('open');
  } catch (e) {
    alert('Server unreachable: ' + e.message);
  }
};

document.getElementById('modal-close').onclick = () =>
  document.getElementById('modal').classList.remove('open');
