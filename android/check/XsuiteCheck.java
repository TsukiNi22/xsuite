// Tests of the signature check on a computer: the vectors of RFC 8032, then the refusals (check.sh)
package dev.tsukini.xsuite;

public final class XsuiteCheck {
    private static int _failures = 0;

    private XsuiteCheck() {}

    private static void expect(boolean condition, String what) {
        if (condition) return;
        System.err.println("check: failed: " + what);
        ++_failures;
    }

    private static byte[] hex(String text) {
        byte[] out = new byte[text.length() / 2];

        for (int i = 0; i < out.length; ++i) out[i] = (byte) Integer.parseInt(text.substring(2 * i, 2 * i + 2), 16);
        return out;
    }

    public static void main(String[] args) {
        String[][] vectors = {
            {"d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a", "",
                "e5564300c360ac729086e2cc806e828a84877f1eb8e5d974d873e065224901555fb8821590a33bacc61e39701cf9b46bd25bf5f0595bbe24655141438e7a100b"},
            {"3d4017c3e843895a92b70aa74d1b7ebc9c982ccf2ec4968cc0cd55f12af4660c", "72",
                "92a009a9f0d4cab8720e820b5f642540a2b27b5416503f8fb3762223ebdb69da085ac1e43e15996e458f3613d0f11d8c387b2eaeb4302aeeb00d291612bb0c00"},
            {"fc51cd8e6218a1a38da47ed00230f0580816ed13ba3303ac5deb911548908025", "af82",
                "6291d657deec24024827e69c3abe01a30ce548a284743a445e3680d7db5ac3ac18ff9b538d16f290ae67f760984dc6594a7c15e9716ed28dc027beceea1ec40a"},
        };

        for (String[] vector: vectors) {
            byte[] key = hex(vector[0]);
            byte[] message = hex(vector[1]);
            byte[] signature = hex(vector[2]);
            expect(Ed25519.verify(key, message, signature), "valid signature of " + vector[0]);

            byte[] other = signature.clone();
            other[0] ^= 1;
            expect(!Ed25519.verify(key, message, other), "changed signature of " + vector[0]);
            expect(!Ed25519.verify(key, new byte[]{1, 2, 3}, signature), "other message of " + vector[0]);
        }

        expect(!Ed25519.verify(new byte[31], new byte[0], new byte[64]), "short key");
        expect(!Ed25519.verify(hex(vectors[0][0]), new byte[0], new byte[63]), "short signature");
        expect(Keys.raw(Keys.BUILTIN) != null && Keys.raw(Keys.BUILTIN).length == 32, "built-in key");
        expect(Keys.raw("not a key") == null, "no key");
        expect(!Keys.signed(new byte[0], new byte[64], "", Keys.BUILTIN), "unsigned message");

        if (_failures > 0) System.exit(1);
        System.out.println("check: ok");
    }
}
