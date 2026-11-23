/* This Processing sketch demonstrates streaming video
 * to Arduino at 128x64 resolution, suitable for SSD1306 display.
 * Since the display is monochrome, we pack every 8 pixels into 1 byte.
 * So each frame is 128x64/8 = 1KB. Frame header (signature) is 4 ascii numbers
 * 61,62,63,64 (this signals the beginning of a frame).
 * The header is followed by 1KB frame data.
 * Communication is through Serial.
 * Three dithering methods are provided:
 * - direct thresholding (no dithering)
 * - random dithering
 * - ordered dithering
 * Running this sketch requires installing the Processing Video library
 * Change the serialName to match your Serial port name
 */
 
import processing.video.*; 
import processing.serial.*;

Capture cam; 
Serial port;

final int CW = 640, CH = 480, Cfps = 30; // capture resolution and frame rate: choose one that your computer suports
final int BAUD_RATE = 460800;  // serial baud rate
final int W=128, H=64, fps = 15; // target image resolution and frame rate, limited by serial baud rate
final int delay_time = 1000/fps;

// !!! Change serialName to match your Serial port name !!!
final String serialName = "/dev/tty.wchusbserial10";

void setup() { 
  size(128, 64); 
  cam = new Capture(this, CW, CH, Cfps);  // create webcam object
  cam.start(); 
  port = new Serial(this, serialName, BAUD_RATE);  // create serial port
} 

long prev_time = 0;
byte[] bf = new byte[W*H/8];  // bit frame buffer
byte[] hd = new byte[] {61,62,63,64};  // 4-byte frame header
int[] mat={  // 4x4 ordered dither matrix
16,128,32,160,
192,64,224,96,
48,176,16,144,
240,112,208,80};

void draw() { 
  if (cam.available()) { 
    cam.read();
    PImage img = cam.get();  // get camera buffer
    img.resize(W, H);        // resize to target WxH

    background(0,0,0);
    float avg=0.0;
    for(int i=0;i<W*H;i++) { avg+=brightness(img.pixels[i]); }
    avg /= (W*H);  // calculate average brightness
    avg *= 1.25; // calibrate brightness for better perceptual result
    int idx=0, thres;
    for(int j=0;j<H;j++) {
      for(int i=0;i<W;i++,idx++) {
        int c=(int)(brightness(img.pixels[idx]));
        c=(int)(c/avg*127);  // normalize each pixel to medium gray
        thres=127;  // method 1: direct thresholding
        //thres=(int)random(0,255);  // uncomment this line for method 2: random dither
        //thres=mat[(j%4)*4+(i%4)];  // uncomment this line for method 3: 4x4 ordered dither
        
        // the following code packs frame data
        // each pixel is packed into one bit
        // and the order has to match the OLED display buffer
        int Bidx=i+(j/8)*128;  // Byte index
        int bit=j%8; // bit index
        img.pixels[idx]=color(c>thres?255:0);
        bf[Bidx]=(byte)((c>thres)?(bf[Bidx]|(1<<bit)):(bf[Bidx]&(~(1<<bit))));
      }
    }
    img.updatePixels();
    image(img, 0, 0);
    if(millis() > prev_time + delay_time) {
      prev_time = millis();
      port.write(hd);  // send frame header / signature
      port.write(bf);  // send frame buffer
    }
  } 
} 
 
