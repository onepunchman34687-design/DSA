import { defineConfig } from 'vite'
import react from '@vitejs/plugin-react'

export default defineConfig({
  plugins: [react()],
  base: './',
  server: {
    proxy: { '/api': 'http://localhost:8080' }
  },
  // Use transformIndexHtml to add Cache-Control meta tags
  plugins: [
    react(),
    {
      name: 'add-cache-control',
      transformIndexHtml(html) {
        // Add Cache-Control meta tags after the charset meta tag
        const modified = html.replace(
          '<meta charset="UTF-8" />',
          '<meta charset="UTF-8" /><meta http-equiv="Cache-Control" content="no-store" /><meta http-equiv="Pragma" content="no-cache" /><meta http-equiv="Expires" content="0" />'
        )
        return modified
      }
    }
  ]
})
