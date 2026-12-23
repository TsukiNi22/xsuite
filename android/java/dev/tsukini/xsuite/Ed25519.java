// Verification of an Ed25519 signature (RFC 8032), public data only: the Android of MIN_SDK has no provider for it (plain Java)
package dev.tsukini.xsuite;

import java.math.BigInteger;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.util.Arrays;

final class Ed25519 {
    private static final BigInteger TWO = BigInteger.valueOf(2);
    private static final BigInteger P = TWO.pow(255).subtract(BigInteger.valueOf(19)); // field
    private static final BigInteger L = TWO.pow(252).add(new BigInteger("27742317777372353535851937790883648493")); // order
    private static final BigInteger D = BigInteger.valueOf(-121665).multiply(BigInteger.valueOf(121666).modInverse(P)).mod(P); // curve
    private static final BigInteger SQRT_M1 = TWO.modPow(P.subtract(BigInteger.ONE).shiftRight(2), P); // square root of -1
    private static final Point BASE = decompress(encodeNumber(BigInteger.valueOf(4).multiply(BigInteger.valueOf(5).modInverse(P)).mod(P)));
    private static final int KEY_SIZE = 32;
    private static final int SIGNATURE_SIZE = 64;

    // Extended coordinates: x = X/Z, y = Y/Z, x*y = T/Z
    private static final class Point {
        final BigInteger x;
        final BigInteger y;
        final BigInteger z;
        final BigInteger t;

        Point(BigInteger x, BigInteger y, BigInteger z, BigInteger t) {
            this.x = x;
            this.y = y;
            this.z = z;
            this.t = t;
        }
    }

    private Ed25519() {}

    // publicKey: the 32 raw bytes; false for a wrong signature as for a malformed one
    static boolean verify(byte[] publicKey, byte[] message, byte[] signature) {
        if (publicKey.length != KEY_SIZE || signature.length != SIGNATURE_SIZE) return false;

        Point key = decompress(publicKey);
        byte[] r = Arrays.copyOfRange(signature, 0, KEY_SIZE);
        BigInteger s = number(Arrays.copyOfRange(signature, KEY_SIZE, SIGNATURE_SIZE));
        if (key == null || s.compareTo(L) >= 0) return false;

        BigInteger k = number(sha512(r, publicKey, message)).mod(L);
        Point negated = new Point(P.subtract(key.x).mod(P), key.y, key.z, P.subtract(key.t).mod(P));
        // [s]B - [k]A == R
        return Arrays.equals(encode(add(multiply(BASE, s), multiply(negated, k))), r);
    }

    private static byte[] sha512(byte[] r, byte[] key, byte[] message) {
        try {
            MessageDigest digest = MessageDigest.getInstance("SHA-512");
            digest.update(r);
            digest.update(key);
            return digest.digest(message);
        } catch (NoSuchAlgorithmException e) {
            throw new IllegalStateException("no SHA-512", e);
        }
    }

    // Little endian, unsigned
    private static BigInteger number(byte[] bytes) {
        byte[] reversed = new byte[bytes.length];

        for (int i = 0; i < bytes.length; ++i) reversed[i] = bytes[bytes.length - 1 - i];
        return new BigInteger(1, reversed);
    }

    private static byte[] encodeNumber(BigInteger value) {
        byte[] big = value.toByteArray();
        byte[] out = new byte[KEY_SIZE];

        for (int i = 0; i < big.length && i < KEY_SIZE; ++i) out[i] = big[big.length - 1 - i];
        return out;
    }

    // Null when the bytes are no point of the curve
    private static Point decompress(byte[] bytes) {
        byte[] copy = bytes.clone();
        int sign = (copy[KEY_SIZE - 1] >> 7) & 1;

        copy[KEY_SIZE - 1] &= 0x7f;
        BigInteger y = number(copy);
        if (y.compareTo(P) >= 0) return null;

        BigInteger yy = y.multiply(y).mod(P);
        BigInteger u = yy.subtract(BigInteger.ONE).mod(P);
        BigInteger v = D.multiply(yy).add(BigInteger.ONE).mod(P);
        BigInteger v3 = v.multiply(v).multiply(v).mod(P);
        BigInteger v7 = v3.multiply(v3).multiply(v).mod(P);
        BigInteger exponent = P.subtract(BigInteger.valueOf(5)).shiftRight(3);
        BigInteger x = u.multiply(v3).multiply(u.multiply(v7).modPow(exponent, P)).mod(P);
        BigInteger check = v.multiply(x).multiply(x).mod(P);

        if (!check.equals(u)) {
            if (!check.equals(P.subtract(u).mod(P))) return null;
            x = x.multiply(SQRT_M1).mod(P);
        }
        if (x.signum() == 0 && sign == 1) return null;
        if ((x.testBit(0) ? 1 : 0) != sign) x = P.subtract(x);
        return new Point(x, y, BigInteger.ONE, x.multiply(y).mod(P));
    }

    private static byte[] encode(Point point) {
        BigInteger inverse = point.z.modInverse(P);
        BigInteger x = point.x.multiply(inverse).mod(P);
        byte[] out = encodeNumber(point.y.multiply(inverse).mod(P));

        if (x.testBit(0)) out[KEY_SIZE - 1] |= (byte) 0x80;
        return out;
    }

    // Complete on this curve: doubles a point too
    private static Point add(Point p, Point q) {
        BigInteger a = p.y.subtract(p.x).multiply(q.y.subtract(q.x)).mod(P);
        BigInteger b = p.y.add(p.x).multiply(q.y.add(q.x)).mod(P);
        BigInteger c = p.t.multiply(q.t).multiply(D).multiply(TWO).mod(P);
        BigInteger d = p.z.multiply(q.z).multiply(TWO).mod(P);
        BigInteger e = b.subtract(a);
        BigInteger f = d.subtract(c);
        BigInteger g = d.add(c);
        BigInteger h = b.add(a);

        return new Point(e.multiply(f).mod(P), g.multiply(h).mod(P), f.multiply(g).mod(P), e.multiply(h).mod(P));
    }

    private static Point multiply(Point point, BigInteger scalar) {
        Point result = new Point(BigInteger.ZERO, BigInteger.ONE, BigInteger.ONE, BigInteger.ZERO); // neutral

        for (int i = scalar.bitLength() - 1; i >= 0; --i) {
            result = add(result, result);
            if (scalar.testBit(i)) result = add(result, point);
        }
        return result;
    }
}
