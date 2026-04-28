#!/usr/bin/env python3
"""
Image Asset Converter for PenguinOS
Converts PNG/JPEG images to optimized BMP format
"""

import os
import sys
from pathlib import Path

def convert_image_to_bmp(input_path, output_path, width=None, height=None):
    """Convert image to BMP format, optionally resizing"""
    try:
        from PIL import Image
        
        img = Image.open(input_path)
        
        # Convert to RGB if needed
        if img.mode in ('RGBA', 'LA', 'P'):
            # Preserve transparency by converting to RGBA
            if img.mode != 'RGBA':
                img = img.convert('RGBA')
        elif img.mode != 'RGB':
            img = img.convert('RGB')
        
        # Resize if dimensions specified
        if width and height:
            img = img.resize((width, height), Image.LANCZOS)
        
        # Save as BMP
        img.save(output_path, 'BMP')
        
        return True, f"Converted {input_path} -> {output_path} ({img.width}x{img.height})"
    
    except ImportError:
        return False, "PIL not installed - install with: pip install Pillow"
    except Exception as e:
        return False, f"Error converting {input_path}: {str(e)}"

def generate_c_header(images):
    """Generate C header file for image data"""
    header = """/* Auto-generated image asset header */
#ifndef IMAGE_ASSETS_H
#define IMAGE_ASSETS_H

#include <stdint.h>

"""
    
    for name, width, height in images:
        header += f"/* {name} - {width}x{height} */\n"
        header += f"extern const uint32_t {name}_pixels[];\n"
        header += f"#define {name.upper()}_WIDTH  {width}\n"
        header += f"#define {name.upper()}_HEIGHT {height}\n\n"
    
    header += "#endif\n"
    
    return header

def main():
    """Main converter function"""
    print("=== PenguinOS Image Asset Converter ===\n")
    
    resources_dir = Path('resources')
    
    # Scan for PNG/JPEG files
    images = []
    conversions = []
    
    if resources_dir.exists():
        for img_file in resources_dir.glob('*.png') + resources_dir.glob('*.jpg') + resources_dir.glob('*.jpeg'):
            output_file = resources_dir / f"{img_file.stem}.bmp"
            conversions.append((str(img_file), str(output_file)))
            images.append((img_file.stem, 0, 0))  # Will update with actual dims
    
    if not conversions:
        print("[*] No PNG/JPEG files found in resources/")
        print("[*] Asset manager script should have created BMP files")
        return
    
    print(f"[*] Found {len(conversions)} image(s) to convert\n")
    
    success_count = 0
    for input_path, output_path in conversions:
        ok, msg = convert_image_to_bmp(input_path, output_path)
        status = "[+]" if ok else "[-]"
        print(f"{status} {msg}")
        if ok:
            success_count += 1
    
    print(f"\n[+] Converted {success_count}/{len(conversions)} images successfully")
    
    # Generate header file
    try:
        header = generate_c_header(images)
        with open('include/image_assets.h', 'w') as f:
            f.write(header)
        print("[+] Generated include/image_assets.h")
    except Exception as e:
        print(f"[-] Failed to generate header: {e}")

if __name__ == '__main__':
    try:
        main()
    except KeyboardInterrupt:
        print("\n[-] Interrupted")
        sys.exit(1)
    except Exception as e:
        print(f"[-] Error: {e}")
        sys.exit(1)
