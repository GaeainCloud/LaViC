package com.gaea.util.doe;

import javax.crypto.Cipher;
import java.math.BigInteger;
import java.security.PrivateKey;
import java.security.PublicKey;
import java.util.Base64;

public final class RsaCrypto {

    private static final String ALGORITHM = "RSA";
    private static final String TRANSFORM = "RSA/ECB/PKCS1Padding"; // 最常用的 RSA 填充

    /** 公钥加密 */
    public static byte[] encrypt(byte[] plain, PublicKey pub) throws Exception {
        Cipher cipher = Cipher.getInstance(TRANSFORM);
        cipher.init(Cipher.ENCRYPT_MODE, pub);
        return cipher.doFinal(plain);
    }

    /** 私钥解密 */
    public static byte[] decrypt(byte[] cipherText, PrivateKey pri) throws Exception {
        Cipher cipher = Cipher.getInstance(TRANSFORM);
        cipher.init(Cipher.DECRYPT_MODE, pri);
        return cipher.doFinal(cipherText);
    }


    public static void main(String[] args) throws Exception {
        /* 1. 加载 PEM 密钥（复用之前工具类的方法） */
        PublicKey  pub = RsaKeyUtil.loadPublicKey("D:\\javaSoftware\\04.idea\\workspace\\lavic_service_V2.0\\lavic_core\\src\\main\\resources\\serviceData\\rsa\\rsa_public.pem");
        PrivateKey pri = RsaKeyUtil.loadPrivateKey("D:\\javaSoftware\\04.idea\\workspace\\lavic_service_V2.0\\lavic_core\\src\\main\\resources\\serviceData\\rsa\\rsa_private.pem");

        /* 2. 待加密内容 */
        String plainText = "{\"ctrlparam\":\"start\",\"ctrltype\":\"processctrl\",\"simid\":\"sostep_231503000045686784-多域防空反导演习\"}";
        System.out.println("原文： " + plainText);

        /* 3. 加密 → Base64 方便打印 */
        byte[] cipherBytes = RsaCrypto.encrypt(plainText.getBytes(), pub);
        // 一行搞定
        String hex = new BigInteger(cipherBytes).toString(16);
//        System.out.println("(加密后)十六进制：" + hex);

        String cipherBase64 = Base64.getEncoder().encodeToString(cipherBytes);
        System.out.println("加密后： " + cipherBase64);

        /* 4. 解密 */
        byte[] plainBytes = RsaCrypto.decrypt(cipherBytes, pri);
        String decrypted = new String(plainBytes);
        System.out.println("解密后： " + decrypted);
    }
}