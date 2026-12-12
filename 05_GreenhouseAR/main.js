import {DURATION,GreenhouseGame} from './model.js';
import {GreenhouseView} from './view.js';
import {MarkerTracking} from './tracking.js';

const el = id => document.getElementById(id);
const arena = el('arena');
const status = el('status');
const start = el('start');
const aim = el('aim');
const camera = el('camera');
const shutter = el('shutter');
const game = new GreenhouseGame();
const initial = 'Ловите зелёные ростки и пропускайте янтарные колючки.';
let view;
let tracking;
let cameraMode = false;
let found = false;
let feedback = initial;
let feedbackUntil = 0;
let last = performance.now();

try {
  view = await GreenhouseView.create(arena);
  start.disabled = false;
  status.textContent = initial;
  camera.disabled = false;
} catch (error) {
  status.textContent = 'Не удалось открыть сцену. Запустите Start.bat, проверьте папку models и поддержку WebGL 2.';
  start.disabled = true;
  camera.disabled = true;
  throw error;
}

function clock() {
  const seconds = Math.ceil(DURATION-game.elapsed);
  return [Math.floor(seconds/60),seconds%60].map(n=>String(n).padStart(2,'0')).join(':');
}

function label(id,value) {
  const node = el(id);
  const text = String(value);
  if (node.textContent !== text) node.textContent = text;
}

function render(now) {
  const delta = Math.min((now-last)/1000,0.1);
  last = now;
  if (cameraMode) {
    const pose = tracking.update(now);
    found = Boolean(pose);
    view.setPose(pose);
    shutter.disabled = !found;
    aim.classList.toggle('found',found);
  }
  if (!cameraMode || found) game.update(delta);
  view.show(game.active,game.elapsed);
  view.draw();
  label('time',clock());
  label('wave',game.wave+1+'/3');
  label('score',game.score);
  label('streak',game.streak);
  if (game.state === 'ended') {
    start.textContent = 'Ещё раз';
    label('status','Время вышло. Очки: '+game.score+' · Ростки: '+game.hits);
  } else if (cameraMode && !found) {
    label('status','Наведите камеру на маркер №23. Игра на паузе.');
  } else if (game.state === 'ready' || now < feedbackUntil) {
    label('status',feedback);
  } else {
    label('status','');
  }
  status.hidden = !status.textContent;
  requestAnimationFrame(render);
}

function select(cell) {
  if (cameraMode && !found) return;
  const result = game.select(cell);
  if (!result) return;
  const texts = {hit:'Росток пойман!',decoy:'Колючка. Штраф 5 очков.',miss:'Промах. Серия сброшена.'};
  feedback = texts[result];
  feedbackUntil = performance.now()+680;
}

start.addEventListener('click',()=>{
  game.start();
  feedback = 'Волна 1. Следите за грядкой.';
  feedbackUntil = performance.now()+1350;
  start.textContent = 'Заново';
  start.blur();
});

view.renderer.domElement.addEventListener('pointerdown',event=>{
  if (cameraMode || event.button !== 0) return;
  const b = view.renderer.domElement.getBoundingClientRect();
  const x = 2*(event.clientX-b.left)/b.width-1;
  const y = 1-2*(event.clientY-b.top)/b.height;
  select(view.pick(x,y));
});

window.addEventListener('keydown',event=>{
  if (event.repeat || event.target.closest('button,a')) return;
  if (cameraMode && event.code === 'Space') {
    event.preventDefault();
    select(view.pick(0,0));
  } else if (!cameraMode && /^[1-9]$/.test(event.key)) {
    select(Number(event.key)-1);
  }
});
const detector = new globalThis.AR.Detector({dictionaryName:'ARUCO',maxHammingDistance:1});
tracking = new MarkerTracking(el('feed'),detector,(size,width)=>new globalThis.POS.Posit(size,width));
const help = el('help');
const normalHelp = help.textContent;
shutter.addEventListener('click',()=>{
  select(view.pick(0,0));
  shutter.blur();
});
camera.addEventListener('click',async ()=>{
  camera.disabled = start.disabled = true;
  try {
    if (cameraMode) {
      tracking.stop();
      cameraMode = false;
      view.setDesktop();
      arena.style.aspectRatio = '';
    } else {
      const {width,height} = await tracking.start();
      arena.style.aspectRatio = width+'/'+height;
      view.setAR(width,height);
      cameraMode = true;
      found = false;
    }
    el('feed').hidden = aim.hidden = shutter.hidden = !cameraMode;
    help.textContent = cameraMode
      ? 'Наведите прицел в центре кадра на росток и нажмите Пробел или «Поймать».'
      : normalHelp;
    camera.textContent = cameraMode ? 'Экранный режим' : 'Включить AR';
    game.reset();
    feedback = cameraMode ? 'Маркер найден. Нажмите «Начать».' : initial;
    start.textContent = 'Начать';
  } catch (error) {
    feedback = 'Камера недоступна. Разрешите доступ в браузере и проверьте настройки Windows.';
    feedbackUntil = performance.now()+5000;
  } finally {
    camera.disabled = start.disabled = false;
    camera.blur();
  }
});
window.addEventListener('pagehide',()=>tracking.stop());
requestAnimationFrame(render);