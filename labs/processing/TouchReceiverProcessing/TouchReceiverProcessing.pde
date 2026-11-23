/* This Processing program demonstrates how to use
 * real piano sounds recorded in audio files
 */
import processing.sound.*;
import processing.serial.*;
Serial port;

SoundFile[] notes = new SoundFile[8];  // 8 sound files: C4 to C5
boolean[] keyispressed = new boolean[8];
final int D=90;  // circle diameter

// draw the circle corresponding to note i
// if note is on, draw in black fill color
// if it's released, draw in white fill color
void drawNote(int i, boolean on){
  fill(on?0:255);
  ellipse(i*100+D/2, 50, D, D);
}

void setup(){
  size(800, 100);
  for (int i=0; i<notes.length; i++) {
    notes[i]=new SoundFile(this, ""+(i+1)+".mp3"); // load audio files from the data folder
    keyispressed[i] = false;
  }
  background(255);  // clear background with white
  for(int i=0;i<8;i++) drawNote(i, false);
  
  // TODO: create Serial port object
  port = new Serial(this, "/dev/cu.wchusbserial110", 115200);
}

void draw() {
  while (port.available() > 0) {
    int state = port.read();
    for (int i = 0; i < 8; i++) {
      boolean on = ((state >> i) & 1) == 1;
      if (on && !keyispressed[i]) {
        notes[i].play();
      }
      drawNote(i, on);
      keyispressed[i] = on;
    }
  }
}

void keyPressed() {
  if(key>='1'&&key<='8') { // variable key has the ascii of the key pressed
    int i=key-'1';  // get note index
    if(keyispressed[i]) return;
    notes[i].play();   
    drawNote(i, true);
    keyispressed[i] = true;
  }
}

void keyReleased() {
  if(key>='1'&&key<='8') {
    int i=key-'1';
    drawNote(i, false);
    keyispressed[i] = false;
  }
}
