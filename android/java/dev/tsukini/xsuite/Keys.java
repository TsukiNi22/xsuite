// The public keys of the catalog: the built-in one and the one a catalog announced to replace it (plain Java)
package dev.tsukini.xsuite;

import java.util.Arrays;
import java.util.Base64;

final class Keys {
    // x::suite::UPDATE_PUBLIC_KEY of libx: a test of the core checks both stay the same
    static final String BUILTIN = "-----BEGIN PUBLIC KEY-----\nMCowBQYDK2VwAyEAAsJW60FVY//bdqBwyblH3W6iewIGkIs4HQzawTQsXMk=\n-----END PUBLIC KEY-----\n";

    // SubjectPublicKeyInfo of an Ed25519 key, before its 32 bytes
    private static final byte[] PREFIX = {0x30, 0x2a, 0x30, 0x05, 0x06, 0x03, 0x2b, 0x65, 0x70, 0x03, 0x21, 0x00};
    private static final int KEY_SIZE = 32;

    private Keys() {}

    // The 32 bytes of a PEM public key, null when it is not an Ed25519 one
    static byte[] raw(String pem) {
        String body = pem.replaceAll("-----[A-Z ]+-----", "").replaceAll("\\s", "");
        byte[] der;

        try {
            der = Base64.getDecoder().decode(body);
        } catch (IllegalArgumentException e) {
            return null;
        }
        if (der.length != PREFIX.length + KEY_SIZE || !Arrays.equals(Arrays.copyOf(der, PREFIX.length), PREFIX)) return null;
        return Arrays.copyOfRange(der, PREFIX.length, der.length);
    }

    // True when one of the keys (PEM, may be empty) signed the message
    static boolean signed(byte[] message, byte[] signature, String... keys) {
        for (String pem: keys) {
            byte[] key = raw(pem);
            if (key != null && Ed25519.verify(key, message, signature)) return true;
        }
        return false;
    }
}
