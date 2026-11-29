<template>
    <svg
      @pointerdown="handlePointerDown"
      @click="handleClick"
      data-testid="connection"
      :style="svgStyles"
    >
      <!-- Hover Path -->
      <path
        v-if="path"
        :d="path"
        stroke="transparent"
        stroke-width="15"
        fill="none"
        class="hover-path"
      />
  
      <!-- Main Path -->
      <path
        v-if="path"
        :d="path"
        :stroke="isSelected ? 'rgb(255, 217, 44)' : 'steelblue'"
        stroke-width="5"
        fill="none"
        class="connection-path"
        :style="computedStyles"
      />
    </svg>
  </template>
  
  <script >
  import { defineComponent, computed } from 'vue';
  import { Presets } from 'rete-vue-plugin';
  
  export default defineComponent({
    props: {
      data: {
        type: Object,
        required: true
      },
      click: {
        type: Function,
        default: null
      },
      styles: {
        type: Function,
        default: null
      }
    },
    setup (props) {
      const path = computed(() => {
        const { path } = Presets.classic.useConnection();
        return path;
      });
  
      const isSelected = computed(() => props.data.selected);
  
      const computedStyles = computed(() => {
        return props.styles ? props.styles(props.data) : {};
      });
  
      const svgStyles = computed(() => ({
        overflow: 'visible',
        position: 'absolute',
        pointerEvents: 'none'
      }));
  
      const handlePointerDown = (event) => {
        event.stopPropagation();
      };
  
      const handleClick = () => {
        if (props.click) {
          props.click();
        }
      };
  
      return {
        path,
        isSelected,
        computedStyles,
        svgStyles,
        handlePointerDown,
        handleClick
      };
    }
  });
  </script>
  
  <style scoped>
  .connection-path {
    pointer-events: auto;
  }
  
  .hover-path {
    pointer-events: auto;
  }
  </style>
  