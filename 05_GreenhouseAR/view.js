import * as THREE from './vendor/three.module.min.js';

import { GLTFLoader } from './vendor/GLTFLoader.js';

const loader = new GLTFLoader();

async function loadPlant(file, color, height) {
  const { scene } = await loader.loadAsync(new URL('./models/' + file, import.meta.url).href);
  const bounds = new THREE.Box3().setFromObject(scene);
  const center = bounds.getCenter(new THREE.Vector3());
  const scale = height / (bounds.max.y - bounds.min.y);
  // The models grow along Y. The tray lies in XY, with Z pointing out of the soil.
  scene.position.set(-center.x, -bounds.min.y, -center.z);
  // Use the game palette instead of multiplying the original green by orange.
  const material = new THREE.MeshStandardMaterial({
    color, roughness: 0.8, emissive: color, emissiveIntensity: 0.22
  });
  scene.traverse(node => {
    if (node.isMesh) node.material = material;
  });
  const upright = new THREE.Group();
  upright.add(scene);
  upright.rotation.x = Math.PI / 2;
  upright.scale.setScalar(scale);
  const target = new THREE.Group();
  target.add(upright);
  target.visible = false;
  return target;
}

const mat = color => new THREE.MeshStandardMaterial({ color, roughness: 0.78 });
const box = (w,h,d,m) => new THREE.Mesh(new THREE.BoxGeometry(w,h,d),m);

export class GreenhouseView {
  static async create(arena) {
    const [sprout, decoy] = await Promise.all([
      loadPlant('crops_leafsStageA.glb', 0x78ed50, 0.67),
      loadPlant('cactus_short.glb', 0xff841b, 0.76)
    ]);
    return new GreenhouseView(arena, sprout, decoy);
  }

  constructor(arena, sprout, decoy) {
    this.renderer = new THREE.WebGLRenderer({alpha:true, antialias:true});
    this.renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1,2));
    arena.querySelector('video').after(this.renderer.domElement);
    this.scene = new THREE.Scene();
    this.desktop = new THREE.PerspectiveCamera(42,16/9,0.05,100);
    this.desktop.position.set(1.05,-2.35,4.55);
    this.desktop.lookAt(0,0,0);
    this.desktop.updateMatrixWorld();
    this.cameraAR = new THREE.PerspectiveCamera(42,16/9,0.05,100);
    this.rig = new THREE.Group();
    this.scene.add(this.rig,new THREE.HemisphereLight(0xebfff2,0x484145,2.25));
    const key = new THREE.DirectionalLight(0xffedcc,2.0);
    key.position.set(-4,3,5);
    this.scene.add(key);

    const tray = box(2.84,2.84,0.23,mat(0x285e4d));
    tray.position.z = -0.10;
    this.rig.add(tray);
    const earth = mat(0x593b35);
    const surround = mat(0x487260);
    this.cells = [];
    for (let i=0;i<9;i++) {
      const holder = new THREE.Group();
      holder.position.set(((i%3)-1)*0.89,(1-Math.floor(i/3))*0.89,0);
      const rim = box(0.82,0.82,0.10,surround);
      const soil = box(0.69,0.69,0.06,earth);
      soil.position.z = 0.065;
      holder.add(rim,soil);
      rim.userData.cell = soil.userData.cell = i;
      this.cells.push(holder);
      this.rig.add(holder);
    }

    this.sprout = sprout;
    this.decoy = decoy;
    this.rig.add(this.sprout,this.decoy);

    this.ray = new THREE.Raycaster();
    this.rotation = new THREE.Matrix4();
    this.observer = new ResizeObserver(() => this.resize(arena));
    this.observer.observe(arena);
    this.resize(arena);
    this.setDesktop();
  }

  resize(arena) {
    const {clientWidth:width,clientHeight:height} = arena;
    if (!width || !height) return;
    this.desktop.aspect = width/height;
    this.desktop.updateProjectionMatrix();
    this.renderer.setSize(width,height,false);
  }

  setDesktop() {
    this.onCamera = false;
    this.rig.visible = true;
    this.rig.position.set(0,0,0);
    this.rig.quaternion.identity();
    this.scene.background = new THREE.Color(0x162c27);
  }

  setAR(width,height) {
    this.onCamera = true;
    this.rig.visible = false;
    this.scene.background = null;
    this.cameraAR.aspect = width/height;
    this.cameraAR.fov = THREE.MathUtils.radToDeg(2*Math.atan(height/(2*width)));
    this.cameraAR.updateProjectionMatrix();
  }

  setPose(pose) {
    this.rig.visible = Boolean(pose);
    if (!pose) return;
    const r = pose.bestRotation;
    const t = pose.bestTranslation;
    // Convert POSIT's positive depth into Three.js camera coordinates.
    this.rotation.set(r[0][0],r[0][1],-r[0][2],0,
                      r[1][0],r[1][1],-r[1][2],0,
                      -r[2][0],-r[2][1],r[2][2],0,
                      0,0,0,1);
    this.rig.quaternion.setFromRotationMatrix(this.rotation);
    this.rig.position.set(t[0],t[1],-t[2]);
  }

  show(active,time) {
    this.sprout.visible = Boolean(active && !active.decoy);
    this.decoy.visible = Boolean(active?.decoy);
    if (!active) return;
    const target = active.decoy ? this.decoy : this.sprout;
    target.position.copy(this.cells[active.cell].position);
    target.position.z = 0.09;
    target.scale.setScalar(0.25 + 0.75*Math.min(1,(time-active.born)/0.12));
    target.rotation.z = Math.sin(time*6)*0.16;
    target.traverse(node => { node.userData.cell = active.cell; });
  }

  pick(x,y) {
    if (!this.rig.visible) return -1;
    this.rig.updateMatrixWorld(true);
    this.ray.setFromCamera(new THREE.Vector2(x,y),this.onCamera ? this.cameraAR : this.desktop);
    const targets = [...this.cells];
    if (this.sprout.visible) targets.push(this.sprout);
    if (this.decoy.visible) targets.push(this.decoy);
    return this.ray.intersectObjects(targets,true)[0]?.object.userData.cell ?? -1;
  }

  draw() {
    this.renderer.render(this.scene,this.onCamera ? this.cameraAR : this.desktop);
  }
}
