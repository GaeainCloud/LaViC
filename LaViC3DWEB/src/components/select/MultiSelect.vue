<template>
    <div class="form-control w-full">
      <label class="label">
        <span class="label-text">{{ label }}</span>
      </label>
      <div class="relative">
        <div
          class="bg-base-100 border border-base-300 rounded-lg p-2 cursor-pointer"
          @click="toggleDropdown"
        >
          <div v-if="selectedValues.length === 0" class="text-gray-500">
            Select options
          </div>
          <div v-else class="flex flex-wrap gap-2">
            <div
              v-for="(value, index) in selectedValues"
              :key="index"
              class="badge badge-primary badge-outline"
            >
              {{ getLabelByValue(value) }}
              <button
                class="btn btn-xs btn-circle btn-ghost ml-2"
                @click.stop="removeValue(value)"
              >
                <svg
                  xmlns="http://www.w3.org/2000/svg"
                  class="h-4 w-4"
                  fill="none"
                  viewBox="0 0 24 24"
                  stroke="currentColor"
                >
                  <path
                    stroke-linecap="round"
                    stroke-linejoin="round"
                    stroke-width="2"
                    d="M6 18L18 6M6 6l12 12"
                  />
                </svg>
              </button>
            </div>
          </div>
        </div>
        <div
          v-if="isDropdownOpen"
          class="absolute z-10 w-full bg-base-100 border border-base-300 rounded-lg shadow-lg mt-2"
        >
          <div
            v-for="option in options"
            :key="option.value"
            class="px-4 py-2 hover:bg-base-200 cursor-pointer"
            :class="{ 'bg-base-200': selectedValues.includes(option.value) }"
            @click="toggleSelection(option.value)"
          >
            <slot name="option" :option="option">
              {{ option.label }}
            </slot>
          </div>
        </div>
      </div>
    </div>
  </template>
  
  <script setup>
  import { ref } from 'vue';
  
  const props = defineProps({
    label: {
      type: String,
      default: 'Select Options',
    },
    options: {
      type: Array,
      required: true,
    },
    modelValue: {
      type: Array,
      default: () => [],
    },
  });
  
  const emit = defineEmits(['update:modelValue']);
  
  const selectedValues = ref(props.modelValue);
  const isDropdownOpen = ref(false);
  
  const toggleDropdown = () => {
    isDropdownOpen.value = !isDropdownOpen.value;
  };
  
  const toggleSelection = (value) => {
    if (selectedValues.value.includes(value)) {
      selectedValues.value = selectedValues.value.filter((v) => v !== value);
    } else {
      selectedValues.value.push(value);
    }
    emit('update:modelValue', selectedValues.value);
  };
  
  const removeValue = (value) => {
    selectedValues.value = selectedValues.value.filter((v) => v !== value);
    emit('update:modelValue', selectedValues.value);
  };
  
  const getLabelByValue = (value) => {
    const option = props.options.find((opt) => opt.value === value);
    return option ? option.label : '';
  };
  </script>