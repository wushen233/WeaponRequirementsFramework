package {
    import flash.display.Shape;
    import flash.display.Graphics;
    import flash.display.Sprite;
    import flash.text.TextField;
    import flash.text.TextFormat;
    import flash.text.TextFormatAlign;

    public class WRFRequirements extends Sprite {
        private static var preview:Object;
        private static var selected:Number = -1;
        public static function sync(menu:Object, node:Number):void {
            if (node < 0 || selected != node || !preview || !preview.damage || !menu) return;
            try {
                var page:Object = menu.CurrentPage;
                var card:Object = page && page.ItemCard_mc;
                if (!card || !card.InfoObj || !page.List_mc || !page.List_mc.selectedEntry ||
                    Number(page.List_mc.selectedEntry.nodeID) != node) return;
                var values:Array = [];
                var rate:Number = 0;
                var total:Number = 0;
                for each (var stat:Object in card.InfoObj) {
                    if (!stat) continue;
                    var key:String = String(stat.text).toLowerCase();
                    var base:Number = Number(stat.value);
                    if (key == "$rof" || key == "fire rate" || String(stat.id).toLowerCase() == "stats_rof")
                        rate = base;
                    if (key != "$dmg" || !(base > 0)) continue;
                    var index:int = int(stat.damageType) - 1;
                    var amount:Number = index >= 0 && index < preview.damage.length ? preview.damage[index] : -1;
                    if (amount < 0) amount = Math.round(base * preview.factor);
                    if (!isFinite(amount)) return;
                    values.push(amount);
                    total += amount;
                }
                if (!values.length) return;
                for (var i:int = 0; i < card.numChildren; ++i) {
                    var clip:Object = card.getChildAt(i);
                    if (!("EntryHolder_mc" in clip)) continue;
                    var holder:Object = clip.EntryHolder_mc;
                    if (!holder || holder.numChildren != values.length) continue;
                    var first:Object = holder.getChildAt(0);
                    if (!("Icon_mc" in first) || !first.Icon_mc || first.Icon_mc.currentFrame <= 6) continue;
                    for (var j:int = 0; j < values.length; ++j) {
                        var field:TextField = holder.getChildAt(j).Value_tf as TextField;
                        if (field && field.text != String(values[j])) field.text = String(values[j]);
                    }
                    var dps:Object = card.getChildByName("FusionDps");
                    if (dps && dps.Value_tf && rate > 0) dps.Value_tf.text = String(Math.round(total * rate / 60));
                    return;
                }
            } catch (error:Error) { }
        }

        private static const glyphs:Object = {
            Unarmed:"fist", Pistol:"pistol", Energy:"bolt", Grenade:"grenade",
            Melee:"sledge", Minigun:"rocket", Rifle:"rifle", Shotgun:"rifle", Sniper:"rifle", Automatic:"rifle"
        };

        public static function cacheValue(item:Object):String {
            return item.wrf ? item.wrfKey : String(item.value);
        }

        public static function rows(code:Object, original:Array, node:Number):Array {
            selected = node;
            preview = null;
            try {
                if (!code || !code.itemRequirements || code.inlineTab) return original;
                preview = code.itemRequirements();
                var cells:Array = preview ? preview.cells as Array : null;
                if (!cells || !cells.length) return original;
                var key:String = "";
                for each (var cell:Object in cells) {
                    var tag:String = String(cell.tag);
                    if (tag.charAt(0) == "[" && tag.charAt(tag.length - 1) == "]")
                        tag = tag.substring(1, tag.length - 1);
                    var glyph:String = glyphs[tag] as String;
                    var runs:Array = lookup(code, "fhl:" + tag);
                    if (!runs && glyph) runs = lookup(code, "fhg:" + glyph);
                    cell.symbol = tag;
                    cell.runs = runs;
                    key += tag + ":" + cell.level + ":" + cell.unmet + ":" + (runs ? runs.length : 0) + "|";
                }
                return [{text:"$REQUIRES", value:"", wrfKey:key, wrf:cells}].concat(original ? original : []);
            } catch (error:Error) { }
            return original;
        }

        private static function lookup(code:Object, key:String):Array {
            try {
                var runs:Array = code.listIcon(key, 0, -1) as Array;
                if (runs && runs.length >= 5) return runs;
            } catch (error:Error) { }
            return null;
        }

        private static function builtin(tag:String, size:Number, ink:uint):Shape {
            var shape:Shape = new Shape();
            var g:Graphics = shape.graphics;
            g.beginFill(ink);
            if (tag == "Unarmed") {
                for (var i:int = 0; i < 4; ++i)
                    g.drawRoundRect(7 + 13*i, i == 1 ? 6 : (i == 3 ? 14 : 10), 11, i == 1 ? 22 : (i == 3 ? 14 : 18), 5);
                g.moveTo(9,31); g.lineTo(57,31); g.lineTo(54,43);
                g.lineTo(46,51); g.lineTo(46,59); g.lineTo(18,59);
                g.lineTo(18,52); g.lineTo(7,44); g.lineTo(3,35); g.lineTo(9,31);
                g.endFill();
                g.lineStyle(2.5,0,0.65);
                g.moveTo(8,31); g.lineTo(30,31); g.lineTo(26,39); g.lineTo(16,40);
            } else if (tag == "Energy") {
                g.moveTo(26,3); g.lineTo(52,3); g.lineTo(35,26); g.lineTo(49,26);
                g.lineTo(14,62); g.lineTo(25,36); g.lineTo(12,36); g.lineTo(26,3);
            } else if (tag == "Grenade") {
                g.drawRoundRect(12,20,38,39,24);
                g.drawRect(23,10,16,8); g.drawRect(22,4,25,5);
                g.endFill(); g.lineStyle(4,ink); g.moveTo(46,6); g.lineTo(58,30);
            } else if (tag == "Melee") {
                g.moveTo(4,51); g.lineTo(19,36); g.lineTo(12,29); g.lineTo(17,24);
                g.lineTo(23,30); g.lineTo(48,5); g.lineTo(60,3); g.lineTo(57,17);
                g.lineTo(33,40); g.lineTo(39,46); g.lineTo(34,51); g.lineTo(27,44);
                g.lineTo(12,59); g.lineTo(4,51);
            } else if (tag == "Minigun") {
                g.drawRoundRect(5,18,22,27,6);
                g.drawRect(29,21,31,4); g.drawRect(29,29,31,4); g.drawRect(29,37,31,4);
                g.drawRect(44,18,6,26); g.drawRect(10,46,13,7);
            } else if (tag == "Pistol") {
                g.drawRoundRect(3,13,58,14,4);
                g.moveTo(6,26); g.lineTo(34,26); g.lineTo(30,33); g.lineTo(24,33);
                g.lineTo(18,55); g.lineTo(3,55); g.lineTo(10,32); g.lineTo(6,26);
                g.endFill(); g.lineStyle(3,ink); g.moveTo(22,39); g.lineTo(34,39); g.lineTo(37,26);
            } else if (glyphs[tag] == "rifle") {
                g.drawRect(3,26,46,10); g.drawRect(49,28,14,4);
                g.drawRect(3,36,10,6); g.drawRect(19,36,6,10);
                if (tag != "Shotgun") g.drawRect(31,36,8,13);
                if (tag == "Sniper") g.drawRoundRect(18,15,24,8,4);
            } else {
                g.drawCircle(32,32,25); g.drawCircle(32,32,17); g.drawCircle(32,32,6);
            }
            g.endFill();
            shape.scaleX = shape.scaleY = size / 64;
            return shape;
        }

        private static function icon(runs:Array, size:Number, ink:uint):Shape {
            var shape:Shape = new Shape();
            var unit:Number = size / 64;
            var alpha:int = -1;
            for (var i:int = 0; i + 4 < runs.length; i += 5) {
                if (int(runs[i+3]) != alpha) {
                    alpha = int(runs[i+3]);
                    shape.graphics.beginFill(ink, alpha / 255);
                }
                shape.graphics.drawRect(runs[i]*unit, runs[i+1]*unit, runs[i+2]*unit, unit);
            }
            shape.graphics.endFill();
            return shape;
        }

        public static function display(extra:Array, entries:Array, tracked:Array, condition:Object, dps:Object, pitch:Number):void {
            if (!extra.length || !extra[0].wrf || !entries.length) return;
            var row:Object = entries[0];
            var cells:Array = extra[0].wrf;
            var source:TextField = row.Value_tf as TextField;
            var label:TextField = row.Label_tf as TextField;
            if (!source || !label) return;
            source.text = "";
            var target:Number = row.y;
            if (condition && condition.parent == row.parent) {
                target = condition.y + pitch;
            } else {
                for each (var candidate:Object in tracked) {
                    if (candidate.label && candidate.clip.parent == row.parent)
                        target = Math.min(target, candidate.clip.y);
                }
                if (dps && dps.parent == row.parent) target = Math.min(target, dps.y);
            }
            for each (var item:Object in tracked) {
                if (item.clip.parent == row.parent && item.clip.y >= target - 0.5) item.clip.y += pitch;
            }
            if (dps && dps.parent == row.parent && dps.y >= target - 0.5) dps.y += pitch;
            row.y = target;
            var right:Number = source.x + source.width;
            var midpoint:Number = (label.x + right) / 2;
            var left:Number = label.x + label.textWidth + 8;
            var width:Number = Math.min(source.height * 2, (right - left) / cells.length);
            var size:Number = Math.min(source.height * 0.72, width * 0.42);
            for (var n:int = cells.length - 1; n >= 0; --n) {
                var cell:Object = cells[n];
                var ink:uint = cell.unmet ? 0xFF5757 : 0x68E074;
                var number:TextField = new TextField();
                number.embedFonts = source.embedFonts;
                number.selectable = number.mouseEnabled = false;
                number.x = right - width + size;
                number.width = width - size;
                number.height = source.height;
                var fmt:TextFormat = source.defaultTextFormat;
                fmt.align = TextFormatAlign.RIGHT;
                fmt.color = ink;
                number.defaultTextFormat = fmt;
                number.text = String(cell.level);
                if (number.textWidth + 4 > number.width) {
                    fmt.size = Math.max(8, Math.floor(Number(fmt.size) * (number.width - 4) / number.textWidth));
                    number.setTextFormat(fmt);
                }
                number.y = source.y + (source.height - number.textHeight - 4) / 2;
                row.addChild(number);
                var art:Shape = cell.runs ? icon(cell.runs, size, ink) : builtin(cell.symbol, size, ink);
                art.x = right - Math.min(number.width, number.textWidth + 4) - size - 2;
                if (cells.length == 2 && n == 0) {
                    var anchor:Number = Math.min(art.x, Math.max(left, midpoint - size * 0.8));
                    number.x += anchor - art.x;
                    art.x = anchor;
                }
                art.y = source.y + (source.height - size) / 2;
                row.addChild(art);
                right = art.x - Math.min(8, Math.max(0, art.x - left - width));
            }
        }
    }
}

