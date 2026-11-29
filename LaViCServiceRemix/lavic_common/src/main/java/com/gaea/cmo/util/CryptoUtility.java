package com.gaea.cmo.util;

import javax.crypto.Cipher;
import javax.crypto.spec.IvParameterSpec;
import javax.crypto.spec.SecretKeySpec;
import java.security.MessageDigest;
import java.util.Arrays;
import java.util.List;
import java.util.stream.Collectors;
import java.util.stream.IntStream;

/**
 * The type Crypto utility.
 */
public class CryptoUtility {

    /**
     * Hex string to byte array byte [ ].
     *
     * @param s the s
     * @return the byte [ ]
     */
    public static byte[] hexStringToByteArray(String s) {
        int len = s.length();
        byte[] data = new byte[len / 2];
        for (int i = 0; i < len; i += 2) {
            data[i / 2] = (byte) ((Character.digit(s.charAt(i), 16) << 4)
                    + Character.digit(s.charAt(i + 1), 16));
        }
        return data;
    }

    private static final String IV_STRING_0 = "0123456789abcdef0123456789abcdef";
    private static final byte[] IV_STRING = hexStringToByteArray(IV_STRING_0);

    /**
     * The entry point of application.
     *
     * @param args the input arguments
     * @throws Exception the exception
     */
    public static void main(String[] args) throws Exception {
//        Long timeEpoch = System.currentTimeMillis();

        String param =  "PolyTechPresenterEdictor"+ "|" + "17852865495" + "|" +  "MTc4QkZCRkYwMEE1MEYwMHwwMDAwXzAwMDFfMjIxMF8wMjcxXzNBNUFfMjcwM19BMDAwXzQyMkMu" + "|" +"1732147200"
                + "|" + UniqueCode.generate();

        String encrypted = null;
        try {
            encrypted = CryptoUtility.encrypt("17852865495", param);
        } catch (Exception e) {
            e.printStackTrace();
        }

        System.out.println(encrypted);


        //String timeEpoch = "1626361234";
//        Long timeEpoch = System.currentTimeMillis();
//
//        System.out.println(timeEpoch);
//
//        String encrypted = null;
//        try {
//            encrypted = CryptoUtility.encrypt("13521371290", timeEpoch.toString() + "10");
//        } catch (Exception e) {
//            e.printStackTrace();
//        }
//        System.out.println("授权码 Encrypted: " + encrypted);
//
        String decrypted = decrypt("17852865495", encrypted);
        System.out.println("Decrypted: " + decrypted);
    }


    /**
     * Encrypt string.
     *
     * @param phoneNumber the phone number
     * @param timeEpoch   the time epoch
     * @return the string
     * @throws Exception the exception
     */
    public static String encrypt(String phoneNumber, String timeEpoch) throws Exception {
        byte[] key = generateKey(phoneNumber);
        IvParameterSpec iv = new IvParameterSpec(IV_STRING);
        SecretKeySpec skeySpec = new SecretKeySpec(key, "AES");

        Cipher cipher = Cipher.getInstance("AES/CBC/PKCS5PADDING");
        cipher.init(Cipher.ENCRYPT_MODE, skeySpec, iv);

        byte[] encrypted = cipher.doFinal(timeEpoch.getBytes());

        return IntStream.range(0, encrypted.length)
                .mapToObj(i -> String.format("%03d", encrypted[i] & 0xFF))
                .collect(Collectors.joining("-"));
    }

    /**
     * Decrypt string.
     *
     * @param phoneNumber the phone number
     * @param encrypted   the encrypted
     * @return the string
     * @throws Exception the exception
     */
    public static String decrypt(String phoneNumber, String encrypted) throws Exception {
        byte[] key = generateKey(phoneNumber);
        IvParameterSpec iv = new IvParameterSpec(IV_STRING);
        SecretKeySpec skeySpec = new SecretKeySpec(key, "AES");

        Cipher cipher = Cipher.getInstance("AES/CBC/PKCS5PADDING");
        cipher.init(Cipher.DECRYPT_MODE, skeySpec, iv);

        List<Byte> encryptedByteList = Arrays.stream(encrypted.split("-"))
                .mapToInt(Integer::parseInt)
                .mapToObj(i -> (byte) i)
                .collect(Collectors.toList());

        byte[] encryptedBytes = new byte[encryptedByteList.size()];
        for (int i = 0; i < encryptedByteList.size(); i++) {
            encryptedBytes[i] = encryptedByteList.get(i);
        }

        byte[] original = cipher.doFinal(encryptedBytes);

        return new String(original);
    }

    /**
     * Generate key byte [ ].
     *
     * @param phoneNumber the phone number
     * @return the byte [ ]
     * @throws Exception the exception
     */
    public static byte[] generateKey(String phoneNumber) throws Exception {
        MessageDigest digest = MessageDigest.getInstance("SHA-256");
        return digest.digest(phoneNumber.getBytes("UTF-8"));
    }
}