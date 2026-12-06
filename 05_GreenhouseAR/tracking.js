export class MarkerTracking {
  constructor(video,detector,createEstimator) {
    this.video = video;
    this.detector = detector;
    this.createEstimator = createEstimator;
    this.canvas = document.createElement('canvas');
    this.context = this.canvas.getContext('2d',{willReadFrequently:true});
    this.pose = null;
    this.nextFrame = 0;
  }

  async start() {
    if (!navigator.mediaDevices?.getUserMedia) throw new Error('insecure-context');
    const stream = await navigator.mediaDevices.getUserMedia({audio:false,video:{width:{ideal:640},height:{ideal:480}}});
    try {
      this.video.srcObject = stream;
      await this.video.play();
      const {videoWidth,videoHeight} = this.video;
      const width = Math.min(videoWidth,640);
      const height = Math.round(videoHeight*width/videoWidth);
      this.canvas.width = width;
      this.canvas.height = height;
      this.estimator = this.createEstimator(3.2,width);
      return {width,height};
    } catch (error) {
      this.stop();
      throw error;
    }
  }

  stop() {
    this.video.srcObject?.getTracks().forEach(track=>track.stop());
    this.video.srcObject = null;
    this.pose = null;
    this.nextFrame = 0;
  }

  update(now) {
    if (now < this.nextFrame) return this.pose;
    this.nextFrame = now+55;
    const {width,height} = this.canvas;
    if (this.video.readyState < 2) {
      this.pose = null;
      return null;
    }
    this.context.drawImage(this.video,0,0,width,height);
    const marker = this.detector.detect(this.context.getImageData(0,0,width,height)).find(m=>m.id === 23);
    if (!marker) {
      this.pose = null;
      return null;
    }
    const corners = marker.corners.map(({x,y})=>({x:x-width/2,y:height/2-y}));
    const pose = this.estimator.pose(corners);
    this.pose = pose.bestError >= 0 && pose.bestTranslation?.every(Number.isFinite)
      && pose.bestTranslation[2] > 0.2 && pose.bestRotation?.flat().every(Number.isFinite) ? pose : null;
    return this.pose;
  }
}