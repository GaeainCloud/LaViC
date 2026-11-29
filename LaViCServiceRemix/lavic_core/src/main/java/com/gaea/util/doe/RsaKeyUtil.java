package com.gaea.util.doe;

import java.nio.file.*;
import java.security.*;
import java.security.spec.*;
import java.util.Base64;

public final class RsaKeyUtil {

    private static final String ALGORITHM = "RSA";
    private static final int    KEY_SIZE    = 2048;

    /** 只生成 PEM 格式的密钥对文件 */
    public static void generatePemKeyPair(String publicPemPath,
                                          String privatePemPath) throws Exception {
        KeyPairGenerator kpg = KeyPairGenerator.getInstance(ALGORITHM);
        kpg.initialize(KEY_SIZE);
        KeyPair kp = kpg.generateKeyPair();

        Files.writeString(Paths.get(publicPemPath),  toPem(kp.getPublic(),  "PUBLIC KEY"));
        Files.writeString(Paths.get(privatePemPath), toPem(kp.getPrivate(), "PRIVATE KEY"));
    }

    /* ---------- 工具 ---------- */
    private static String toPem(Key key, String type) {
        return "-----BEGIN " + type + "-----\n"
                + Base64.getMimeEncoder().encodeToString(key.getEncoded())
                + "\n-----END " + type + "-----";
    }

    /** 从 PEM 加载公钥 */
    public static PublicKey loadPublicKey(String pemPath) throws Exception {
        byte[] der = derFromPem(pemPath, "PUBLIC KEY");
        return KeyFactory.getInstance(ALGORITHM)
                .generatePublic(new X509EncodedKeySpec(der));
    }

    /** 从 PEM 加载私钥 */
    public static PrivateKey loadPrivateKey(String pemPath) throws Exception {
        byte[] der = derFromPem(pemPath, "PRIVATE KEY");
        return KeyFactory.getInstance(ALGORITHM)
                .generatePrivate(new PKCS8EncodedKeySpec(der));
    }

    private static byte[] derFromPem(String path, String type) throws Exception {
        String pem = Files.readString(Paths.get(path))
                .replaceAll("-----BEGIN " + type + "-----", "")
                .replaceAll("-----END " + type + "-----", "")
                .replaceAll("\\s", "");
        return Base64.getDecoder().decode(pem);
    }

    /* ---------------- 演示 ---------------- */
    public static void main(String[] args) throws Exception {
        generatePemKeyPair("rsa_public.pem", "rsa_private.pem");
        System.out.println("PEM 密钥对已生成：rsa_public.pem / rsa_private.pem");
    }
}