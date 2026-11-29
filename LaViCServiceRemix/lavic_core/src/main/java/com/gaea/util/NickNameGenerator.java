package com.gaea.util;


import io.dogakday.NicknameGenerator;

/**
 * The type Nick name generator.
 */
public class NickNameGenerator {
    /**
     * Generate nick name string.
     *
     * @return the string
     */
    public static String generateNickName() {


            NicknameGenerator englishCustomGenerator = new NicknameGenerator.NicknameBuilder()
                    .withLanguageMode("English")
                    .withAdjectiveLength(8)
                    .withNounLength(7)
                    .build();
            String englishCustomNickname = englishCustomGenerator.generate();
//            int firstSpaceIndex = englishCustomNickname.indexOf(' ');
//            String englishAdjective = englishCustomNickname.substring(0, firstSpaceIndex);
//            String englishNoun = englishCustomNickname.substring(firstSpaceIndex + 1);

            return englishCustomNickname;
    }

    /**
     * The entry point of application.
     *
     * @param args the input arguments
     */
    public static void main(String[] args) {
        System.out.println(generateNickName());
    }
}
