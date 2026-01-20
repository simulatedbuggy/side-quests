import React, { useState } from 'react';
import { 
  Text, 
  View, 
  StyleSheet, 
  TouchableOpacity, 
  FlatList, 
  Image, 
  ActivityIndicator 
} from 'react-native';

// 1. DATA SHAPE: Define what a product looks like
interface Product {
  id: string;
  name: string;
  brand: string;
  image: string;
  price: number;
}

export default function App() {
  const [cart, setCart] = useState<Product[]>([]);
  const [loading, setLoading] = useState(false);

  // 2. THE MOCK SCANNER: Instead of a camera, we use this function
  const simulateScan = async () => {
    setLoading(true);
    
    // Random barcodes to test different products (Nutella, Coke, Oreos)
    const barcodes = ['3017620422003', '5449000000996', '7622210449283'];
    const randomBarcode = barcodes[Math.floor(Math.random() * barcodes.length)];

    try {
      const url = `https://world.openfoodfacts.org/api/v0/product/${randomBarcode}.json`;
      const res = await fetch(url);
      const json = await res.json();

      if (json.status === 1) {
        const newItem: Product = {
          id: Math.random().toString(), // Generate a unique ID for the list
          name: json.product.product_name || "Unknown Product",
          brand: json.product.brands || "Generic",
          image: json.product.image_front_small_url || 'https://via.placeholder.com/150',
          price: parseFloat((Math.random() * 5 + 1).toFixed(2)) // Random price $1-6
        };

        // Adding to state: [...prev] means "keep old items, add new one at the start"
        setCart((prev) => [newItem, ...prev]);
      }
    } catch (e) {
      console.error("Fetch failed", e);
    } finally {
      setLoading(false);
    }
  };

  // 3. CALCULATION: Sum up the prices
  const totalPrice = cart.reduce((sum, item) => sum + item.price, 0).toFixed(2);

  return (
    <View style={styles.container}>
      {/* HEADER SECTION */}
      <View style={styles.header}>
        <Text style={styles.headerTitle}>Smart Invoice</Text>
        <Text style={styles.headerTotal}>Total: ${totalPrice}</Text>
      </View>

      {/* ACTION BUTTON */}
      <TouchableOpacity 
        style={styles.scanButton} 
        onPress={simulateScan}
        disabled={loading}
      >
        {loading ? (
          <ActivityIndicator color="#fff" />
        ) : (
          <Text style={styles.scanButtonText}>SIMULATE SCAN</Text>
        )}
      </TouchableOpacity>

      {/* LIST SECTION */}
      <FlatList
        data={cart}
        keyExtractor={(item) => item.id}
        contentContainerStyle={styles.listPadding}
        renderItem={({ item }) => (
          <View style={styles.itemCard}>
            <Image source={{ uri: item.image }} style={styles.itemImage} />
            <View style={styles.itemInfo}>
              <Text style={styles.itemName} numberOfLines={1}>{item.name}</Text>
              <Text style={styles.itemBrand}>{item.brand}</Text>
            </View>
            <Text style={styles.itemPrice}>${item.price.toFixed(2)}</Text>
          </View>
        )}
        ListEmptyComponent={
          <View style={styles.emptyBox}>
            <Text style={styles.emptyText}>Your cart is empty.</Text>
            <Text style={styles.emptySubText}>Tap the button above to "scan" an item.</Text>
          </View>
        }
      />
    </View>
  );
}

const styles = StyleSheet.create({
  container: { flex: 1, backgroundColor: '#f4f7f6', paddingTop: 60 },
  header: { padding: 20, alignItems: 'center' },
  headerTitle: { fontSize: 14, color: '#888', textTransform: 'uppercase', letterSpacing: 2 },
  headerTotal: { fontSize: 42, fontWeight: 'bold', color: '#2d3436' },
  
  scanButton: { 
    backgroundColor: '#0984e3', 
    marginHorizontal: 30, 
    padding: 18, 
    borderRadius: 15, 
    alignItems: 'center',
    elevation: 5,
    marginBottom: 20
  },
  scanButtonText: { color: '#fff', fontWeight: 'bold', fontSize: 16 },
  
  listPadding: { paddingBottom: 40 },
  itemCard: { 
    flexDirection: 'row', 
    backgroundColor: '#fff', 
    marginHorizontal: 20, 
    marginVertical: 6, 
    padding: 12, 
    borderRadius: 12, 
    alignItems: 'center',
    shadowColor: '#000',
    shadowOpacity: 0.05,
    shadowOffset: { width: 0, height: 2 },
  },
  itemImage: { width: 50, height: 50, borderRadius: 8, marginRight: 15, backgroundColor: '#f0f0f0' },
  itemInfo: { flex: 1 },
  itemName: { fontSize: 16, fontWeight: '600' },
  itemBrand: { fontSize: 12, color: '#aaa' },
  itemPrice: { fontSize: 16, fontWeight: 'bold', color: '#2d3436' },
  
  emptyBox: { alignItems: 'center', marginTop: 100 },
  emptyText: { fontSize: 18, color: '#ccc', fontWeight: 'bold' },
  emptySubText: { color: '#ddd' }
});