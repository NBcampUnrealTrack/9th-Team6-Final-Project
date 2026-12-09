"""Separate the save-screen artwork and prepare replaceable region photos."""

import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageOps
from scipy.ndimage import distance_transform_edt, gaussian_filter


def box_mask(size, bounds, radius=0):
    mask = Image.new('L', size)
    ImageDraw.Draw(mask).rounded_rectangle(bounds, radius, fill=255)
    return mask


def polygon_mask(size, points):
    mask = Image.new('L', size)
    ImageDraw.Draw(mask).polygon(points, fill=255)
    return mask


def rgba(rgb, alpha):
    result = rgb.convert('RGBA')
    result.putalpha(alpha)
    return result


def channel_mask(basis, score):
    return Image.fromarray(np.uint8(np.clip(score * np.asarray(basis), 0, 255)))


def erase_lettering(image, bounds, light=False):
    pixels = np.array(image.convert('RGB'), dtype=np.float32)
    x0, y0, x1, y1 = bounds
    red, green, blue = np.moveaxis(pixels[y0:y1, x0:x1], -1, 0)
    ink = (red > 155) & (green > 149) & (red > blue - 12) if light else blue > red + 8
    ink = np.asarray(Image.fromarray(np.uint8(ink) * 255).filter(ImageFilter.MaxFilter(5))) > 0
    mask = np.zeros(pixels.shape[:2], dtype=bool)
    mask[y0:y1, x0:x1] = ink
    if not ink.any():
        return image
    indices = distance_transform_edt(mask, return_distances=False, return_indices=True)
    repaired = gaussian_filter(pixels[tuple(indices)], sigma=(1.4, 1.4, 0))
    pixels[mask] = repaired[mask]
    return Image.fromarray(np.uint8(pixels))


def clean_card_edge(reference, crop, outer, inner):
    patch = reference.crop(crop)
    border = np.asarray(box_mask(patch.size, outer, 26), dtype=np.float32)
    hole = np.asarray(box_mask(patch.size, inner, 23), dtype=np.float32)
    red, green, blue = np.moveaxis(np.asarray(patch, dtype=np.float32), -1, 0)
    gold = np.clip((red - blue + 3) / 30, 0, 1) * np.clip((green - 117) / 84, 0, 1)
    shape = np.maximum(0, border - hole) / 255
    return patch, gold, shape


def photograph(source):
    image = ImageOps.fit(source.convert('RGB'), (720, 314), Image.Resampling.LANCZOS)
    # Round the upper corners only. The footer meets the straight lower edge.
    mask = box_mask(image.size, (0, 0, 719, 330), 41).filter(ImageFilter.GaussianBlur(.65))
    return rgba(image, mask)


def automatic_save_flag(paper_reference):
    # Swallowtail hanging from a gold rod, with a separate raster wordmark.
    size = (420, 404)
    def scaled(points):
        return [(4 * x, 4 * y) for x, y in points]

    swallowtail = [(17, 17), (88, 17), (84, 91), (53, 69), (20, 91)]
    contour = polygon_mask(size, scaled(swallowtail))
    shadow = polygon_mask(size, scaled([(x + 1, y + 2) for x, y in swallowtail]))
    shadow = shadow.filter(ImageFilter.GaussianBlur(7)).point(lambda value: value * .65)
    flag = rgba(Image.new('RGB', size, (33, 37, 72)), shadow)
    grain = ImageOps.fit(paper_reference.convert('RGB'), size, Image.Resampling.LANCZOS)
    fabric = Image.blend(grain, Image.new('RGB', size, (109, 95, 151)), .53)
    flag.alpha_composite(rgba(fabric, contour))
    pen = ImageDraw.Draw(flag)
    pen.line(scaled([*swallowtail, swallowtail[0]]), fill=(230, 204, 156, 255), width=8, joint='curve')
    pen.line(scaled([(22, 22), (25, 82), (53, 62), (80, 82), (84, 23)]), fill=(248, 222, 177, 165), width=3, joint='curve')
    pen.line(scaled([(10, 15), (96, 15)]), fill=(60, 55, 99, 255), width=25)
    pen.line(scaled([(10, 12), (96, 12)]), fill=(175, 131, 107, 255), width=22)
    pen.line(scaled([(10, 10), (96, 10)]), fill=(251, 226, 179, 255), width=9)
    for end in (10, 96):
        pen.ellipse((4 * (end - 4), 29, 4 * (end + 4), 65), fill=(227, 194, 146, 255))
        pen.ellipse((4 * (end - 2), 32, 4 * (end + 1), 43), fill=(255, 242, 209, 255))
    return flag.resize((210, 202), Image.Resampling.LANCZOS)


def auto_wordmark():
    artwork = Image.new('RGBA', (244, 110))
    font = ImageFont.truetype('GARAIT.TTF', 100)
    pen = ImageDraw.Draw(artwork)
    left, top, right, bottom = pen.textbbox((0, 0), 'Auto', font=font)
    x = (artwork.width - right - left) / 2
    y = (artwork.height - bottom - top) / 2
    pen.text((x + 1, y + 4), 'Auto', font=font, fill=(36, 37, 75, 203), stroke_width=3)
    pen.text((x, y), 'Auto', font=font, fill=(255, 243, 215, 255), stroke_width=1)
    return artwork


def extract(reference, clean, regions, output, atlas_slots):
    output.mkdir(parents=True, exist_ok=True)
    thumbnails = output / 'Regions'
    thumbnails.mkdir(exist_ok=True)
    clean = clean.convert('RGB').resize(reference.size, Image.Resampling.LANCZOS)
    clean.save(output / 'RestoredScenery.png')
    reference.save(output / 'Reference.png')

    # Preserve the original scenery around the removed controls and their shadows.
    restore = Image.new('L', reference.size)
    pen = ImageDraw.Draw(restore)
    for bounds, radius in [((22, 2, 470, 164), 24), ((4, 140, 535, 366), 20),
                           ((138, 292, 559, 573), 35), ((496, 214, 1178, 622), 42),
                           ((1111, 289, 1542, 573), 35), ((567, 587, 1075, 773), 26)]:
        pen.rounded_rectangle(bounds, radius, fill=255)
    background = Image.composite(clean, reference, restore.filter(ImageFilter.GaussianBlur(13)))
    background.save(output / 'Scenery.png')

    def save(name, image):
        image.save(output / f'{name}.png')

    def bright_art(crop, keep=None):
        patch = reference.crop(crop)
        red, green, blue = np.moveaxis(np.asarray(patch, dtype=np.float32), -1, 0)
        score = np.clip((red - blue + 4) / 25, 0, 1) * np.clip((green - 107) / 104, 0, 1)
        return rgba(patch, channel_mask(keep or Image.new('L', patch.size, 255), score))

    logo_crop = (40, 20, 464, 155)
    logo = bright_art(logo_crop)
    logo_pixels = reference.crop(logo_crop)
    logo_type = box_mask(logo.size, (77, 21, 338, 95))
    logo_ink = np.clip((np.asarray(logo_pixels, dtype=np.float32)[:, :, 0] - 126) / 69, 0, 1)
    save('Logo', Image.alpha_composite(logo, rgba(logo_pixels, channel_mask(logo_type, logo_ink))))

    ribbon_bounds = (13, 154, 521, 362)
    ribbon = reference.crop(ribbon_bounds)
    ribbon = erase_lettering(ribbon, (171, 43, 378, 81))
    body = polygon_mask(ribbon.size, [(12, 88), (40, 47), (89, 32), (124, 28), (209, 27),
                                     (309, 39), (413, 48), (484, 31), (475, 46), (465, 63),
                                     (451, 77), (418, 91), (381, 99), (334, 101), (246, 87),
                                     (184, 85), (114, 98), (71, 109), (34, 123), (37, 103), (24, 99)])
    flourishes = Image.new('L', ribbon.size, 255)
    ImageDraw.Draw(flourishes).rectangle((139, 153, 507, 207), fill=0)
    gold = bright_art(ribbon_bounds, flourishes)
    save('Ribbon', Image.alpha_composite(gold, rgba(ribbon, body.filter(ImageFilter.GaussianBlur(.9)))))

    button_crop = (583, 603, 1058, 713)
    button = reference.crop(button_crop)
    button = erase_lettering(button, (219, 32, 332, 71))
    body = polygon_mask(button.size, [(5, 55), (23, 44), (22, 30), (38, 35), (42, 5),
                                     (77, 3), (102, 10), (105, 16), (246, 18), (390, 17),
                                     (425, 23), (446, 32), (452, 48), (442, 62), (432, 72),
                                     (410, 84), (362, 87), (112, 87), (78, 85), (59, 75), (49, 60), (24, 69)])
    save('Continue', Image.alpha_composite(bright_art(button_crop), rgba(button, body.filter(ImageFilter.GaussianBlur(.85)))))

    back = erase_lettering(reference.crop((764, 705, 852, 755)), (21, 15, 62, 38), light=True)
    capsule = polygon_mask(back.size, [(0, 29), (12, 20), (15, 12), (25, 7), (59, 7),
                                      (69, 12), (73, 22), (83, 27), (73, 31), (70, 40),
                                      (63, 47), (26, 47), (16, 42), (10, 34)])
    save('Back', rgba(back, capsule.filter(ImageFilter.GaussianBlur(.8))))
    arrow = Image.new('RGBA', (136, 96))
    pen = ImageDraw.Draw(arrow)
    cream = (254, 241, 212, 255)
    pen.line([(116, 48), (25, 48), (57, 17)], fill=cream, width=12, joint='curve')
    pen.line([(25, 48), (57, 79)], fill=cream, width=12)
    save('BackArrow', arrow.resize((68, 48), Image.Resampling.LANCZOS))

    patch, gold, ring = clean_card_edge(reference, (148, 295, 550, 559), (20, 17, 379, 239), (24, 21, 375, 235))
    save('Frame', rgba(patch, Image.fromarray(np.uint8(ring * gold * 255)).filter(ImageFilter.GaussianBlur(.45))))
    chosen = (510, 222, 1164, 609)
    patch, gold, ring = clean_card_edge(reference, chosen, (22, 32, 630, 360), (38, 46, 615, 346))
    ornaments = Image.new('L', patch.size)
    pen = ImageDraw.Draw(ornaments)
    pen.rectangle((108, 22, 551, 42), fill=255)
    pen.rectangle((108, 344, 551, 360), fill=255)
    pen.rectangle((302, 0, 350, 44), fill=255)
    pen.polygon([(320, 38), (332, 38), (327, 57), (324, 57)], fill=255)
    pen.rectangle((302, 345, 350, 376), fill=255)
    pen.polygon([(325, 330), (331, 345), (320, 345)], fill=255)
    # Keep the bright gold linework and the central stars away from the photograph.
    emphasis = np.maximum(ring, np.asarray(ornaments) / 255)
    save('SelectedFrame', rgba(patch, Image.fromarray(np.uint8(emphasis * gold * 255)).filter(ImageFilter.GaussianBlur(.4))))

    flowers_crop = (1030, 452, 1127, 509)
    flowers = polygon_mask((97, 57), [(8, 56), (18, 28), (41, 28), (52, 13), (77, 14), (82, 1),
                                        (90, 6), (96, 24), (96, 56)])
    petals = reference.crop(flowers_crop)
    lights = np.min(np.asarray(petals, dtype=np.float32), axis=2)
    save('Flowers', rgba(petals, channel_mask(flowers, np.clip((lights - 136) / 76, 0, 1))))

    footer = reference.crop((548, 508, 1124, 569))
    footer = erase_lettering(footer, (17, 12, 197, 38), light=True)
    footer = erase_lettering(footer, (366, 12, 558, 38), light=True)
    footer = erase_lettering(footer, (254, 42, 323, 60), light=True)
    save('Footer', rgba(footer, box_mask(footer.size, (0, -26, 575, 60), 23).filter(ImageFilter.GaussianBlur(.75))))
    side_footer = reference.crop((174, 471, 524, 531))
    side_footer = erase_lettering(side_footer, (12, 13, 99, 43), light=True)
    side_footer = erase_lettering(side_footer, (249, 13, 340, 43), light=True)
    save('SideFooter', rgba(side_footer, box_mask(side_footer.size, (0, -23, 349, 59), 18).filter(ImageFilter.GaussianBlur(.75))))

    for name, bounds, lettering, radius in [
        ('RegionBadge', (551, 282, 721, 333), (57, 10, 151, 43), 23),
        ('SlotBadge', (992, 278, 1115, 322), (30, 8, 107, 34), 18),
    ]:
        badge = erase_lettering(reference.crop(bounds), lettering, light=True)
        w, h = badge.size
        inset = (7, 4, w - 7, h - 6) if name == 'RegionBadge' else (15, 4, w - 3, h - 4)
        badge = rgba(badge, box_mask(badge.size, inset, radius).filter(ImageFilter.GaussianBlur(.9)))
        if name == 'RegionBadge':
            # Extend the watercolor wash while keeping the diamond and curved ends undistorted.
            wide = Image.new('RGBA', (280, 65))
            for left, right, width, offset in [(0, 58, 65, 0), (58, 109, 190, 65), (143, 170, 25, 255)]:
                wide.alpha_composite(badge.crop((left, 0, right, 51)).resize((width, 65), Image.Resampling.LANCZOS), (offset, 0))
            badge = wide
        save(name, badge)
    save('AutoBadge', automatic_save_flag(reference.crop((745, 513, 904, 563))))
    save('AutoWordmark', auto_wordmark())

    shadow = Image.new('RGB', (420, 270), (29, 44, 91))
    mask = box_mask(shadow.size, (31, 29, 390, 239), 25).filter(ImageFilter.GaussianBlur(13)).point(lambda x: x * .51)
    save('Shadow', rgba(shadow, mask))
    empty = Image.blend(background.crop((502, 402, 1232, 735)), Image.new('RGB', (730, 333), (74, 88, 139)), .58)
    save('Empty', photograph(empty))

    # The gallery includes clean crops of the three regions shown in the approved mockup.
    atlas_crops = {'R01': (704, 378, 1167, 580), 'R02': (226, 366, 613, 538), 'R09': (1307, 367, 1696, 538)}
    for region_number in range(1, 18):
        region = f'R{region_number:02d}'
        if atlas_slots and region in atlas_crops:
            photograph(atlas_slots.crop(atlas_crops[region])).save(thumbnails / f'{region}.png')
            continue
        source, = regions.glob(f'{region}*.png')
        with Image.open(source) as photo:
            photograph(photo).save(thumbnails / f'{region}.png')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('reference', type=Path)
    parser.add_argument('clean_scenery', type=Path)
    parser.add_argument('region_images', type=Path, help='Directory with one PNG beginning with each region ID R01–R17')
    parser.add_argument('output', type=Path)
    parser.add_argument('--atlas-slot-images', type=Path, help='Use the 1920×1080 gallery preview for R01, R02 and R09')
    args = parser.parse_args()
    with Image.open(args.reference) as original, Image.open(args.clean_scenery) as restored:
        atlas_slots = None
        if args.atlas_slot_images:
            with Image.open(args.atlas_slot_images) as preview:
                if preview.size != (1920, 1080):
                    parser.error('--atlas-slot-images must be the 1920×1080 gallery preview')
                atlas_slots = preview.convert('RGB')
        extract(original.convert('RGB'), restored, args.region_images, args.output, atlas_slots)
