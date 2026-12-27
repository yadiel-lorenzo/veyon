package io.github.yadiellorenzo.veyonteacher;
import java.awt.image.BufferedImage; import java.io.*; import java.nio.file.*; import java.util.*; import javax.imageio.ImageIO;
/** Opens the large picture like the Android app, with a new connection and with the open one: key file, port, picture */
public class Z {
  static final long t0 = System.currentTimeMillis();
  static void log(String s) { System.out.println(String.format("%5.1f %s", (System.currentTimeMillis() - t0) / 1000.0, s)); }
  static class L implements Client.Listener { final String name; volatile long first; int closed; L(String n) { name = n; }
    public void onConnected(Client c) {} public void onMessage(Client c, UUID f, int m, Map<String, Object> a) {}
    public void onScreen(Client c) { if (first == 0) first = System.nanoTime(); }
    public void onClosed(Client c, boolean d, String r) { closed++; log(name + " closed " + d + " " + r); } }
  static long wait(L l, long start) throws Exception { for (int i = 0; i < 1500 && l.first == 0; i++) Thread.sleep(5); return l.first == 0 ? -1 : (l.first - start) / 1000000; }
  static int[] small(Screen s) { int[] r = new int[32 * 18 * 3]; synchronized (s) { for (int y = 0; y < 18; y++) for (int x = 0; x < 32; x++) { long[] c = new long[3]; int n = 0;
    for (int j = y * s.height / 18; j < (y + 1) * s.height / 18; j++) for (int i = x * s.width / 32; i < (x + 1) * s.width / 32; i++, n++) { int p = s.pixels[j * s.width + i]; c[0] += p >> 16 & 255; c[1] += p >> 8 & 255; c[2] += p & 255; }
    for (int k = 0; k < 3; k++) r[(y * 32 + x) * 3 + k] = (int) (c[k] / n); } } return r; }
  static int diff(int[] a, int[] b) { long t = 0; for (int i = 0; i < a.length; i++) t += Math.abs(a[i] - b[i]); return (int) (t / a.length); }
  public static void main(String[] a) throws Exception {
    Client.jpeg = new Client.Jpeg() { public int[] decode(byte[] d, int n, int w, int h) { try { return ImageIO.read(new ByteArrayInputStream(d, 0, n)).getRGB(0, 0, w, h, null, 0, w); } catch (Exception e) { return null; } } };
    Login k = Login.withKey(new Key("teacher", new String(Files.readAllBytes(Paths.get(a[0]))))); int port = Integer.parseInt(a[1]);
    L sl = new L("small"); Client c = new Client("127.0.0.1", port, k, 500, 1500, sl); c.start(); Thread.sleep(6000);
    int[] before = small(c.screen()); log("small " + c.screen().width + "x" + c.screen().height);
    for (int i = 0; i < 3; i++) { L l = new L("new"); long s = System.nanoTime(); Client n = new Client("127.0.0.1", port, k, 4096, 40, l); n.start(); log("NEW CONNECTION " + wait(l, s) + " ms"); n.close(); Thread.sleep(700); }
    int bad = 0; for (int i = 0; i < 12; i++) { L l = new L("view"); long s = System.nanoTime(); c.setPicture(4096, 40, l); long ms = wait(l, s); int d = diff(before, small(c.screen()));
      if (i < 4 || ms < 0 || d > 6) log("OPEN CONNECTION " + ms + " ms " + c.screen().width + "x" + c.screen().height + " difference " + d); if (ms < 0 || d > 6 || c.screen().width != c.screen().sourceWidth) bad++;
      Thread.sleep(i % 3 * 500 + 100); L old = sl; old.first = 0; s = System.nanoTime(); c.setPicture(500, 1500, null); ms = wait(old, s); d = diff(before, small(c.screen())); if (ms < 0 || d > 6 || c.screen().width > 500) { bad++; log("BACK " + ms + " ms difference " + d); } Thread.sleep(i % 2 * 400); }
    log("switched 12 times, bad " + bad + ", closed " + sl.closed);
    Screen s = c.screen(); BufferedImage i = new BufferedImage(s.width, s.height, 1); i.setRGB(0, 0, s.width, s.height, s.pixels, 0, s.width); ImageIO.write(i, "png", new File(a[2])); System.exit(0);
  }
}
