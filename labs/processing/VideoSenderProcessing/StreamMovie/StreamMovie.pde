/* This Processing sketch demonstrates streaming movie
 * to Arduino at 128x64 resolution, suitable for SSD1306 display.
 * Since the display is monochrome, we pack every 8 pixels into 1 byte.
 * So each frame is 128x64/8 = 1KB. Frame header (signature) is 4 ascii numbers
 * 61,62,63,64 (this signals the beginning of a frame).
 * The header is followed by 1KB frame data.
 * Communication is through Serial.
 * Grayscale to binary image conversion is implemented using
 * Floyd–Steinberg (FS) diffusion algorithm:
 * https://en.wikipedia.org/wiki/Floyd%E2%80%93Steinberg_dithering
 * Running this sketch requires installing the Processing Video library
 * Change the serialName to match your Serial port name
 */
 
import processing.video.*;
import processing.serial.*;

Movie myMovie;
Serial port;

final String movieName = "totoro.mp4"; // sample movie name
final int MW = 854, MH = 480; // movie's original resolution
final int BAUD_RATE = 460800; // serial baud rate
final int W=128, H=64, fps = 15; // target omage resolution and frame rate
final int delay_time = 1000/fps; // delay between every two frames

// !!! Change serialName to match your Serial port name !!!
final String serialName =  "/dev/cu.wchusbserial110";

void setup() {
  size(256, 64);
  printArray(Serial.list()); // print all available serial ports
  port = new Serial(this, serialName, BAUD_RATE);
  myMovie = new Movie(this, movieName);
  myMovie.loop();
}

long prev_time = 0;
float[] buffer = new float[W*H];
byte[] bf = new byte[W*H/8]; // bit frame buffer
byte[] hd = new byte[] {61,62,63,64}; // 4-byte frame header (signature)

void draw() {
  if(myMovie.available()) {
    myMovie.read();
    PImage img = myMovie.get();
    PImage orig = img.copy();
    img.resize(W, H);
    orig.resize(W, H);
    background(0,0,0);
    float avg=0.0;
    for(int i=0;i<W*H;i++) { avg+=brightness(img.pixels[i]); }
    avg /= (W*H);  // calculate average brightness
    avg *= 1.25; // calibrate brightness for better perceptual result
    int idx=0;
    for(int j=0;j<H;j++) {
      for(int i=0;i<W;i++,idx++) {
        int c=(int)(brightness(img.pixels[idx]));
        c=(int)(c/avg*127);  // normalize each pixel to medium gray
        buffer[idx]=c;  // store value in buffer
      }
    }
    idx=0;
    for(int j=0;j<H;j++) {
      for(int i=0;i<W;i++,idx++) {
        if(i==0||i==W-1||j==H-1) continue;
        float oldp = buffer[idx];
        int newp = (int)(oldp>127?255:0);
        float error = oldp-newp;
        buffer[(j)*W+(i+1)]+=error*7/16;
        buffer[(j+1)*W+(i-1)]+=error*3/16;
        buffer[(j+1)*W+i]+=error*5/16;
        buffer[(j+1)*W+(i+1)]+=error*1/16;
        int Bidx=i+(j/8)*128;  // Byte index
        int bit=j%8; // bit index
        img.pixels[idx]=color(newp);
        bf[Bidx]=(byte)((newp>0)?(bf[Bidx]|(1<<bit)):(bf[Bidx]&(~(1<<bit))));
      }
    }
    img.updatePixels();
    image(orig, 0, 0); // show original video on the left
    image(img, W, 0);  // show dithered video on the right
    if(millis() > prev_time + delay_time) { // send one frame every delay_time milliseconds
      prev_time = millis();
      port.write(hd);  // send frame header / signature
      port.write(bf);  // send frame buffer
    }
  }
}
