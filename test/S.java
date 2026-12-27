package io.github.yadiellorenzo.veyonteacher;
import java.awt.image.BufferedImage; import java.io.*; import java.nio.file.*; import java.util.*; import javax.imageio.ImageIO;
/** Saves what the teacher sees: key file, port, file of the picture */
public class S { public static void main(String[] a) throws Exception {
  Client.jpeg = new Client.Jpeg() { public int[] decode(byte[] d, int n, int w, int h) { try { return ImageIO.read(new ByteArrayInputStream(d, 0, n)).getRGB(0, 0, w, h, null, 0, w); } catch (Exception e) { return null; } } };
  Login k = Login.withKey(new Key("teacher", new String(Files.readAllBytes(Paths.get(a[0])))));
  Client c = new Client("127.0.0.1", Integer.parseInt(a[1]), k, 4096, 100, new Client.Listener() {
    public void onConnected(Client c) {} public void onScreen(Client c) {} public void onMessage(Client c, UUID f, int cmd, Map<String, Object> m) {}
    public void onClosed(Client c, boolean d, String r) { System.out.println("closed " + d + " " + r); } });
  c.start(); Thread.sleep(5000);
  Screen s = c.screen(); if (s == null) { System.out.println("no picture"); System.exit(1); }
  BufferedImage i = new BufferedImage(s.width, s.height, BufferedImage.TYPE_INT_RGB);
  synchronized (s) { i.setRGB(0, 0, s.width, s.height, s.pixels, 0, s.width); }
  ImageIO.write(i, "png", new File(a[2])); System.exit(0); } }
