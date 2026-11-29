/** @type {import('tailwindcss').Config} */

export default {
  content: [
    "./index.html",
    "./src/**/*.{vue,js,ts,jsx,tsx}",
  ],
  darkMode: 'class',
  theme: {
    extend: {
      colors: {
        primary: {
          "50": "#ffffff",
          "100": "#eaf0fc",
          "200": "#cbd9f7",
          "300": "#9fb9f0",
          "400": "#5886eb",
          "500": "#2563eb",
          "600": "#0d4ad0",
          "700": "#0740bd",
          "800": "#01339e",
          "900": "#012676"
        },
        secondary: {
          "50": "#ccd6f6",
          "100": "#b4c2ef",
          "200": "#99abe6",
          "300": "#708adc",
          "400": "#2d54d3",
          "500": "#1e40af",
          "600": "#132e87",
          "700": "#0c2574",
          "800": "#071956",
          "900": "#040e30"
        },
        neutral: {
          "50": "#ffffff",
          "100": "#ffffff",
          "200": "#ffffff",
          "300": "#ffffff",
          "400": "#ffffff",
          "500": "#f3f4f6",
          "600": "#d4d9e2",
          "700": "#c2cada",
          "800": "#a9b6d0",
          "900": "#8fa0c1"
        },
      },
      borderRadius: {
        DEFAULT: '6px',
      },
      fontFamily: {
        sans: ['Inter', 'system-ui', 'sans-serif'],
        serif: ['Merriweather', 'Georgia', 'serif'],
        mono: ['Fira Code', 'monospace'],
        display: ['Montserrat', 'system-ui', 'sans-serif'],
        handwriting: ['Caveat', 'cursive'],
      }
    }
  }
} 