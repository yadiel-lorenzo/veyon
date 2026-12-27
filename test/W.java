package io.github.yadiellorenzo.veyonteacher;
import java.io.*; import java.net.*; import java.util.*;
/** Logs in with a Windows account several times and measures how long everybody else has to wait: user, password, port */
public class W {
  static final long t0 = System.currentTimeMillis();
  static void log(String s) { System.out.println(String.format("%5.1f %s", (System.currentTimeMillis() - t0) / 1000.0, s)); }
  static volatile boolean done; static volatile long longest; static volatile int count;
  public static void main(String[] a) throws Exception {
    final int port = Integer.parseInt(a[2]); Login k = Login.withPassword(a[0], a[1]);
    Thread t = new Thread() { public void run() { while (!done) { long s = System.nanoTime(); try (Socket c = new Socket("127.0.0.1", port)) { c.setSoTimeout(60000); DataInputStream in = new DataInputStream(c.getInputStream()); in.readFully(new byte[12]); c.getOutputStream().write("RFB 003.008\n".getBytes()); in.readFully(new byte[in.readUnsignedByte()]); } catch (IOException e) { log("other " + e); } longest = Math.max(longest, (System.nanoTime() - s) / 1000000); count++; try { Thread.sleep(50); } catch (InterruptedException e) { } } } };
    t.start();
    for (int i = 0; i < 6; i++) { final long s = System.nanoTime(); final long[] r = {0, 0}; final boolean[] denied = {false};
      Client c = new Client("127.0.0.1", port, k, 500, 1500, new Client.Listener() {
        public void onConnected(Client c) { r[0] = (System.nanoTime() - s) / 1000000; } public void onScreen(Client c) { if (r[1] == 0) r[1] = (System.nanoTime() - s) / 1000000; }
        public void onMessage(Client c, UUID f, int m, Map<String, Object> x) {} public void onClosed(Client c, boolean d, String x) { denied[0] = d; } });
      c.start(); for (int j = 0; j < 400 && r[1] == 0 && !denied[0]; j++) Thread.sleep(50);
      log("LOGIN " + (i + 1) + ": connected " + r[0] + " ms, picture " + r[1] + " ms" + (denied[0] ? " REFUSED" : "")); c.close(); Thread.sleep(i < 3 ? 200 : 4000); }
    done = true; t.join(); log("OTHERS waited at most " + longest + " ms (" + count + " times)"); System.exit(0);
  }
}
