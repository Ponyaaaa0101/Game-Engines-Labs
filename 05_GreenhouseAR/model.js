const LENGTH = 45;
export const DURATION = 3 * LENGTH;
const PERIOD = [2.05, 1.65, 1.37];
const VISIBLE = [1.73, 1.36, 1.10];

export class GreenhouseGame {
  constructor(random = Math.random) {
    this.random = random;
    this.reset();
  }

  reset() {
    this.state = 'ready';
    this.elapsed = this.score = this.streak = this.hits = this.serial = 0;
    this.active = null;
    this.next = 0.6;
    this.previous = -1;
  }

  start() {
    this.reset();
    this.state = 'playing';
  }

  get wave() { return Math.min(2, Math.floor(this.elapsed / LENGTH)); }

  update(delta) {
    if (this.state !== 'playing') return;
    this.elapsed = Math.min(DURATION, this.elapsed + delta);
    if (this.elapsed >= DURATION) {
      this.state = 'ended';
      this.active = null;
      return;
    }
    if (this.active && this.elapsed >= this.active.until) {
      if (!this.active.decoy) this.streak = 0;
      this.active = null;
    }
    if (this.elapsed < this.next) return;
    let cell = Math.floor(this.random() * (this.previous < 0 ? 9 : 8));
    if (this.previous >= 0 && cell >= this.previous) cell++;
    this.previous = cell;
    this.serial++;
    this.active = { cell, decoy: this.serial % 4 === 0, born: this.elapsed, until: this.elapsed + VISIBLE[this.wave] };
    this.next = this.elapsed + PERIOD[this.wave];
  }

  select(cell) {
    if (this.state !== 'playing') return null;
    if (this.active?.cell !== cell) {
      this.streak = 0;
      return 'miss';
    }
    const { decoy } = this.active;
    this.active = null;
    if (decoy) {
      this.score = Math.max(0, this.score - 5);
      this.streak = 0;
      return 'decoy';
    }
    this.streak++;
    this.hits++;
    this.score += 10 + 2 * Math.min(this.streak - 1, 5);
    return 'hit';
  }
}