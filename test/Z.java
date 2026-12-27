package io.github.yadiellorenzo.veyonteacher;
import java.awt.image.BufferedImage; import java.io.*; import java.nio.file.*; import java.util.*; import javax.imageio.ImageIO;
/** Small pictures like the grid of the Android app, alone and next to a large picture: key file, port, name */
public class Z {
  static final long t0 = System.currentTimeMillis();
  static void log(String s) { System.out.println(String.format("%5.1f %s", (System.currentTimeMillis() - t0) / 1000.0, s)); }
  static String state(Client c) {
    Screen s = c.screen(); if (s == null) return "no screen";
    int bright = 0; synchronized (s) { for (int p : s.pixels) if ((p & 0xffffff) != 0) bright++; }
    return s.width + "x" + s.height + " of " + s.sourceWidth + "x" + s.sourceHeight + " bright " + 100L * bright / s.pixels.length + "%";
  }
  static Client open(final String name, Login k, int port, int width, int interval) {
    Client c = new Client("127.0.0.1", port, k, width, interval, new Client.Listener() {
      int n; public void onConnected(Client c) { log(name + " connected"); }
      public void onScreen(Client c) { if (n++ < 3) log(name + " picture " + n + " " + state(c)); }
      public void onMessage(Client c, UUID f, int cmd, Map<String, Object> m) {}
      public void onClosed(Client c, boolean d, String r) { log(name + " closed " + d + " " + r); } });
    c.start(); return c;
  }
  public static void main(String[] a) throws Exception {
    Client.jpeg = new Client.Jpeg() { public int[] decode(byte[] d, int n, int w, int h) { try { return ImageIO.read(new ByteArrayInputStream(d, 0, n)).getRGB(0, 0, w, h, null, 0, w); } catch (Exception e) { return null; } } };
    Login k = Login.withKey(new Key("teacher", new String(Files.readAllBytes(Paths.get(a[0]))))); int port = Integer.parseInt(a[1]);
    Client small = open("small", k, port, 500, 1500);
    Thread.sleep(12000); log("SMALL ALONE " + state(small));
    Client large = open("large", k, port, 4096, 40);
    Thread.sleep(9000); log("SMALL WITH LARGE " + state(small)); log("LARGE " + state(large)); large.close();
    Client second = open("second", k, port, 500, 1500);
    Thread.sleep(9000); log("SMALL AFTER " + state(small)); log("SECOND SMALL " + state(second));
    Screen s = small.screen(); BufferedImage i = new BufferedImage(s.width, s.height, 1); i.setRGB(0, 0, s.width, s.height, s.pixels, 0, s.width);
    ImageIO.write(i, "png", new File(a[2])); System.exit(0);
  }
}
