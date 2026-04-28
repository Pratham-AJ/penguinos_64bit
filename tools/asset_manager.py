#!/usr/bin/env python3
"""
Asset Manager for PenguinOS
Downloads and processes images for the OS
"""

import os
import sys
from urllib.request import urlretrieve
from PIL import Image
import io

# Asset definitions: (name, url, width, height, format)
# Creative Commons sources: Pixabay (CC0), Unsplash (CC0), Wikimedia Commons
ASSETS = [
    # Logo - Professional penguin from Creative Commons
    # Using a simple penguin silhouette that works well at any size
    {
        'name': 'logo_penguin',
        'url': None,  # Will generate as smooth black penguin
        'width': 256,
        'height': 256,
        'format': 'BMP',
        'style': 'penguin'  # Special handler for penguin shape
    },
    # App Icons - modern flat design with symbols
    {
        'name': 'icon_calc',
        'url': None,  # Calculator symbol
        'width': 128,
        'height': 128,
        'color': '#FF9500',  # Orange
        'format': 'BMP',
        'symbol': 'calculator'
    },
    {
        'name': 'icon_editor',
        'url': None,  # Editor symbol
        'width': 128,
        'height': 128,
        'color': '#00A8FF',  # Blue
        'format': 'BMP',
        'symbol': 'document'
    },
    {
        'name': 'icon_snake',
        'url': None,  # Snake game symbol
        'width': 128,
        'height': 128,
        'color': '#00D084',  # Green
        'format': 'BMP',
        'symbol': 'snake'
    },
    {
        'name': 'icon_explorer',
        'url': None,  # File explorer symbol
        'width': 128,
        'height': 128,
        'color': '#FFD60A',  # Yellow
        'format': 'BMP',
        'symbol': 'folder'
    },
    {
        'name': 'icon_terminal',
        'url': None,  # Terminal/CLI symbol
        'width': 128,
        'height': 128,
        'color': '#E91E63',  # Magenta
        'format': 'BMP',
        'symbol': 'terminal'
    },
    # Background - modern gradient or pattern
    {
        'name': 'bg_desktop',
        'url': None,  # Modern dark gradient
        'width': 1920,
        'height': 1080,
        'color': '#0B1929',  # Dark blue base
        'format': 'BMP',
        'style': 'gradient'
    },
    # Boot splash - professional startup screen
    {
        'name': 'splash_boot',
        'url': None,  # PenguinOS boot splash
        'width': 1920,
        'height': 1080,
        'color': '#0F2948',  # Darker blue
        'format': 'BMP',
        'style': 'splash'
    }
]

def ensure_resources_dir():
    """Create resources directory if it doesn't exist"""
    os.makedirs('resources', exist_ok=True)
    print("[+] Resources directory ready")

def create_placeholder_image(width, height, color_hex, style=None, symbol=None):
    """Create professional placeholder images with styles and symbols"""
    try:
        from PIL import Image, ImageDraw
        
        # Convert hex color to RGB
        hex_color = color_hex.lstrip('#')
        r, g, b = tuple(int(hex_color[i:i+2], 16) for i in (0, 2, 4))
        
        if style == 'penguin':
            # Create a simple penguin silhouette
            img = Image.new('RGB', (width, height), color=(245, 245, 245))
            draw = ImageDraw.Draw(img)
            
            # Penguin body (black)
            cx, cy = width // 2, height // 2
            scale = min(width, height) // 2.5
            
            # Main body (circle)
            draw.ellipse([cx - scale*0.4, cy - scale*0.3, cx + scale*0.4, cy + scale*0.5], 
                        fill=(0, 0, 0))
            # Head (smaller circle)
            draw.ellipse([cx - scale*0.3, cy - scale*0.6, cx + scale*0.3, cy - scale*0.1], 
                        fill=(0, 0, 0))
            # Eyes (white)
            eye_dist = scale * 0.15
            draw.ellipse([cx - eye_dist - scale*0.08, cy - scale*0.35, 
                         cx - eye_dist + scale*0.08, cy - scale*0.2], fill=(255, 255, 255))
            draw.ellipse([cx + eye_dist - scale*0.08, cy - scale*0.35,
                         cx + eye_dist + scale*0.08, cy - scale*0.2], fill=(255, 255, 255))
            # Pupils (black)
            draw.ellipse([cx - eye_dist - scale*0.04, cy - scale*0.3,
                         cx - eye_dist + scale*0.04, cy - scale*0.22], fill=(0, 0, 0))
            draw.ellipse([cx + eye_dist - scale*0.04, cy - scale*0.3,
                         cx + eye_dist + scale*0.04, cy - scale*0.22], fill=(0, 0, 0))
            # Beak (orange)
            draw.polygon([cx, cy - scale*0.15, cx - scale*0.1, cy, cx + scale*0.1, cy],
                        fill=(255, 165, 0))
            # Feet (orange)
            draw.ellipse([cx - scale*0.25, cy + scale*0.5, cx - scale*0.1, cy + scale*0.7],
                        fill=(255, 165, 0))
            draw.ellipse([cx + scale*0.1, cy + scale*0.5, cx + scale*0.25, cy + scale*0.7],
                        fill=(255, 165, 0))
            
            return img
        
        elif style == 'gradient':
            # Create gradient background (dark to slightly lighter)
            img = Image.new('RGB', (width, height), color=(r, g, b))
            draw = ImageDraw.Draw(img, 'RGBA')
            
            # Subtle gradient overlay
            for y in range(height):
                alpha = int(255 * (1 - y / (height * 2)))
                overlay_r = min(255, r + 20)
                overlay_g = min(255, g + 20)
                overlay_b = min(255, b + 20)
                draw.rectangle([0, y, width, y+1], 
                              fill=(overlay_r, overlay_g, overlay_b, alpha // 3))
            
            return img
        
        elif style == 'splash':
            # Create a professional boot splash screen
            img = Image.new('RGB', (width, height), color=(r, g, b))
            draw = ImageDraw.Draw(img)
            
            # Add centered text area for splash
            splash_text = "PenguinOS"
            draw.text((width//2 - 150, height//2 - 50), splash_text, 
                     fill=(255, 255, 255))
            
            return img
        
        # Symbol-based icons
        if symbol:
            img = Image.new('RGB', (width, height), color=(r, g, b))
            draw = ImageDraw.Draw(img)
            
            # Add white border
            draw.rectangle([4, 4, width-5, height-5], outline=(255, 255, 255), width=3)
            
            # Draw symbol based on type
            cx, cy = width // 2, height // 2
            size = min(width, height) // 4
            
            if symbol == 'calculator':
                # Draw calculator grid
                draw.rectangle([cx - size, cy - size, cx + size, cy + size], 
                             outline=(255, 255, 255), width=2)
                # Grid lines
                for i in range(1, 3):
                    draw.line([(cx - size + i*size, cy - size), 
                              (cx - size + i*size, cy + size)], fill=(255, 255, 255), width=1)
                    draw.line([(cx - size, cy - size + i*size),
                              (cx + size, cy - size + i*size)], fill=(255, 255, 255), width=1)
            
            elif symbol == 'document':
                # Document/paper icon
                draw.rectangle([cx - size//2, cy - size, cx + size//2, cy + size],
                             outline=(255, 255, 255), width=2)
                # Lines on document
                for i in range(3):
                    y = cy - size + 20 + i*15
                    draw.line([(cx - size//2 + 5, y), (cx + size//2 - 5, y)],
                             fill=(255, 255, 255), width=1)
            
            elif symbol == 'snake':
                # Snake segments
                segments = [(cx - 20, cy - 10), (cx, cy - 10), (cx, cy + 10), (cx + 20, cy + 10)]
                for i in range(len(segments) - 1):
                    draw.line([segments[i], segments[i+1]], fill=(255, 255, 255), width=4)
                # Head (circle)
                draw.ellipse([segments[-1][0]-5, segments[-1][1]-5,
                            segments[-1][0]+5, segments[-1][1]+5], fill=(255, 255, 255))
            
            elif symbol == 'folder':
                # Folder icon
                draw.rectangle([cx - size, cy - size//2, cx + size, cy + size],
                             outline=(255, 255, 255), width=2)
                # Folder tab
                draw.polygon([cx - size, cy - size//2, cx - size + 30, cy - size//2,
                            cx - size + 40, cy - size//2 - 20, cx - size, cy - size//2 - 20],
                           outline=(255, 255, 255), fill=(r, g, b))
            
            elif symbol == 'terminal':
                # Terminal/command icon
                draw.rectangle([cx - size, cy - size, cx + size, cy + size],
                             outline=(255, 255, 255), width=2)
                # Prompt character
                draw.text((cx - size + 5, cy - size + 5), ">_", fill=(255, 255, 255))
            
            return img
        
        # Default: solid color with border
        img = Image.new('RGB', (width, height), color=(r, g, b))
        draw = ImageDraw.Draw(img)
        draw.rectangle([2, 2, width-3, height-3], outline=(200, 200, 200), width=2)
        
        return img
    except ImportError:
        print("[-] PIL not available, creating basic BMP header")
        return None

def download_asset(asset):
    """Download or create an asset image"""
    name = asset['name']
    
    # Generate local assets
    if asset['url'] is None:
        print(f"[*] Generating {name}...")
        style = asset.get('style')
        symbol = asset.get('symbol')
        img = create_placeholder_image(asset['width'], asset['height'], 
                                       asset.get('color', '#000000'),
                                       style=style, symbol=symbol)
        if img:
            path = f"resources/{name}.bmp"
            img.save(path, 'BMP')
            print(f"[+] Created {path} ({asset['width']}x{asset['height']})")
            return True
    else:
        print(f"[*] Fetching {name} from web...")
        try:
            path = f"resources/{name}.bmp"
            urlretrieve(asset['url'], path)
            
            # Resize if needed
            try:
                from PIL import Image
                img = Image.open(path)
                if img.size != (asset['width'], asset['height']):
                    img = img.resize((asset['width'], asset['height']), Image.LANCZOS)
                    img.save(path, 'BMP')
                print(f"[+] Downloaded {path} ({asset['width']}x{asset['height']})")
            except ImportError:
                print(f"[+] Downloaded {path} (resize skipped - PIL not available)")
            
            return True
        except Exception as e:
            print(f"[-] Failed to download {name}: {e}")
            # Create placeholder instead
            style = asset.get('style')
            symbol = asset.get('symbol')
            img = create_placeholder_image(asset['width'], asset['height'],
                                          asset.get('color', '#000000'),
                                          style=style, symbol=symbol)
            if img:
                path = f"resources/{name}.bmp"
                img.save(path, 'BMP')
                print(f"[+] Created placeholder {path}")
                return True
    
    return False

def create_index_file():
    """Create an asset index file"""
    index_content = """/* Auto-generated asset index */
#define ASSET_COUNT 8

static const char* asset_paths[] = {
    "/resources/logo_penguin.bmp",
    "/resources/icon_calc.bmp",
    "/resources/icon_editor.bmp",
    "/resources/icon_snake.bmp",
    "/resources/icon_explorer.bmp",
    "/resources/icon_terminal.bmp",
    "/resources/bg_desktop.bmp",
    "/resources/splash_boot.bmp"
};
"""
    
    with open('resources/asset_index.c', 'w') as f:
        f.write(index_content)
    
    print("[+] Created asset_index.c")

def main():
    """Main setup function"""
    print("=== PenguinOS Asset Manager ===")
    
    ensure_resources_dir()
    
    count = 0
    for asset in ASSETS:
        if download_asset(asset):
            count += 1
    
    print(f"\n[+] Processed {count}/{len(ASSETS)} assets")
    
    create_index_file()
    
    print("\n[+] Asset setup complete!")
    print("[*] Next steps:")
    print("    1. Place resource files in /resources/ on the FAT16 image")
    print("    2. Build kernel with: make iso")
    print("    3. Run in QEMU with resource loading enabled")

if __name__ == '__main__':
    try:
        main()
    except KeyboardInterrupt:
        print("\n[-] Interrupted")
        sys.exit(1)
    except Exception as e:
        print(f"[-] Error: {e}")
        sys.exit(1)
